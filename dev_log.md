## 2026-11-30 — Fix shared-file-lock regression header

- Exact shared POSIX file-lock run #46455235400 on `0e7ef8ba` failed before executing the regression because the newly added assertions referenced `errno` and `EINVAL` without including `<errno.h>`.
- Added the missing standard header to the test translation unit. Production code is unchanged; exact-host rerun pending.

---

## 2026-11-30 — Harden shared POSIX file-lock paths

- `file_lock()` opened privileged `/var/lock/<tag>.lock` paths without no-follow or inode validation, then wrote PID metadata through the opened file. A planted symlink could redirect that write; hard links and special files were not rejected, and slash-containing tags could escape the intended lock directory.
- Lock acquisition now opens with `O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK` and mode 0600, then requires an effective-UID-owned single-link regular file without group/world write permission. Empty, dot, dot-dot and slash-containing tags fail closed.
- GNU89/Werror ASan/UBSan regression extended for symlink target preservation, FIFO/directory/hard-link rejection, tag validation, inode ownership/mode/link count and FD_CLOEXEC. Exact-head workflow and XY-C1 Build/TRX/artifact are pending.

---

## 2026-11-30 — Harden the web_ex VPN lease JSON reader

- A source-wide HTTPD scan found `ej_get_vpns_client()` in `web_ex.c` still used plain `fopen("/tmp/vpns.leases")`. The earlier ralink.c lease fix did not cover this separate JSON status callback; a planted symlink could be followed and a FIFO could block the privileged HTTPD worker.
- Moved the descriptor-to-`FILE *` adapter into the common HTTPD lease policy header and routed the web_ex callback through it. The same helper is used by both DNSMasq readers and the ralink VPN table. Extended the GNU89/Werror/ASan/UBSan regression to test regular-file reads and reject symlink/FIFO/directory/missing/invalid paths through the stream API.
- Exact-head HTTPD source contract, host regression and XY-C1 Build/TRX/artifact pending.

---

## 2026-11-30 — Use the HTTPD syslog identifier in NAT capture error reporting

- Parent main SHA: `9bdf93d7b28b268abe6005bf7beed1ef2614b596`.
- Exact XY-C1 run #46450673115 on production source `33ddb0a1a464ff13135e172a89ce53ab1d88ec72` failed during the firmware compile at `httpd/src/ralink.c:474`: `LOGNAME` was undeclared. This is a compile-time defect in the new NAT pipe error path, not an infrastructure failure.
- Use the existing `SYSLOG_ID_HTTPD` identifier from `httpd.h`; pin the logger identifier in the NAT source checker and explicitly include `ralink.c` in the XY-C1 HTTPD source-trigger regression.
- HTTPD run #46450672921 compiled and executed the lease-file and command-output GNU89/ASan/UBSan regressions successfully, then failed in the source checker because the pull_request path list omitted the new NAT policy/test/checker. The matching path entries were added to both push and pull_request in main commit `9bdf93d7`; exact source-triggered rerun is pending.
- Firmware Build/TRX/artifact are not verified; the previous target build stopped at the HTTPD compiler error before TRX verification.

---

## 2026-11-30 — Wire NAT command-pipe regression into pull-request triggers

- Exact HTTPD run #46450672921 on `33ddb0a1`: DNSMasq lease contract and both GNU89/Werror/ASan/UBSan binaries passed; NAT source checker failed because new policy/test/checker paths were added to push but omitted from pull_request.
- Added the same trigger paths to pull_request. Production source and test behavior are unchanged; exact rerun pending.

---

## 2026-11-30 — Remove privileged HTTPD NAT output redirection through shared /tmp

- `ej_nat_table()` redirected privileged `iptables` output to predictable `/tmp/nat.log`. A local user able to plant that path could make a root HTTPD request truncate an arbitrary file through a symlink; a FIFO could block the request during shell redirection.
- Replaced the file round-trip with a fixed-command `popen()` pipe and `pclose()` wait-status handling. Added GNU89/Werror ASan/UBSan coverage for captured output, nonzero child status and invalid inputs; the focused HTTPD workflow now checks the source and test.
- Exact-head HTTPD and XY-C1 Build/TRX/artifact validation pending.

---

## 2026-11-30 — Repair LPRng Checkread checker false positive

- Dedicated Checkread workflow #46449783930 on `0158d57458f9a953043a20370e3095b78c363f20` stopped at source-check step 3; compilation and FIFO runtime were skipped. The failing assertion `"stat(" not in policy` also matched the substring inside `fstat()` in a descriptive comment, so it did not actually distinguish pathname stat from descriptor fstat.
- Narrowed the assertion to reject `stat(path` and `lstat(` rather than rejecting the legitimate `fstat()` substring. Production source, policy implementation and test fixture are unchanged; exact-head workflow rerun pending.
- On `0158d574`, LPRng SIGCHLD #46449783940, AI docs #46449783985, Process inventory #46449784014, MiniUPnP select #46449784082/UDP #46449784117/NFQUEUE #46449784302 and 802.1x #46449784012 passed. XY-C1 #46449784056 and NVRAM #46449784016 were still in progress.

## 2026-11-30 — Prevent LPRng Checkread from blocking on FIFO paths

- `Checkread()` used a blocking `open(O_RDONLY|O_NOCTTY)` and ran its regular-file `fstat()` guard afterward. A FIFO substituted at a file path LPD attempts to read could therefore park a privileged process in `open()` before the guard was reached.
- The read-open helper now uses `O_NONBLOCK`; `Checkread()` fstats the opened descriptor, keeps its regular-file-only check, then clears `O_NONBLOCK` for regular files so normal reads retain their prior semantics. Existing symlink-following behavior is deliberately preserved. NULL path/stat arguments are rejected safely.
- Added a GNU89/Werror/ASan/UBSan regression for regular-file contents and restored flags, symlink compatibility, FIFO/directory rejection, missing/empty/NULL paths, 64 repeated FIFO attempts with stable FD count, and a 10-second hard timeout. Local test PASS; exact-head Actions pending. XY-C1 path filters already include all `trunk/user/LPRng/**` production sources.

## 2026-11-30 — Extend safe lease-file opens to VPN leases

- The HTTPD DNSMasq lease reader was already protected, but ej_vpns_leases() still used fopen("/tmp/vpns.leases") on another file in shared /tmp. A substituted symlink could redirect the reader and a FIFO could stall a web request.
- Generalized the descriptor-to-FILE wrapper to accept a path and routed both DNSMasq and VPN lease displays through the same O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC + fstat/S_ISREG + clear-nonblocking + fdopen policy. Existing generic fixture already exercises regular, symlink, FIFO, directory, missing and invalid paths with FD_CLOEXEC/blocking checks.
- Source contract now pins both DNSMasq IPv4/IPv6 reads and the VPN lease reader to the checked wrapper. The dedicated HTTPD lease workflow is triggered by ralink.c; exact-head rerun pending.

---

## 2026-11-30 — Harden Networkmap dnsmasq lease-file lookup

- Follow-up to the HTTPD reader fix: networkmap's independent lookup_dhcp_list() still opened the same shared /tmp/dnsmasq.leases path with plain fopen(), so a substituted symlink could be followed and an attacker-created FIFO could stall the scanner.
- Added a descriptor-based stream opener that uses O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC, fstats the opened inode, accepts only regular files, clears O_NONBLOCK after validation and then fdopens it. The original missing-file behavior remains a quiet return.
- Added GNU89/Werror/ASan/UBSan coverage for readable regular files, symlinks, FIFOs, directories, missing/empty/null paths, normal blocking flags and FD_CLOEXEC. The existing Networkmap workflow now compiles/runs it and pins both new paths in push/PR triggers.
- HTTPD dnsmasq lease safety SHA 6b9fd1ec: dedicated workflow #46446891281, AI docs #46446891102, Process inventory #46446890979, MiniUPnP NFQUEUE #46446890922/select #46446891103/UDP #46446891390 and 802.1x #46446890994 PASS. NVRAM #46446891028 PASS; XY-C1 #46446891030 was still building. Local MIPS/runtime L4 not claimed.

---

## 2026-11-30 — Harden HTTPD dnsmasq lease-file opening

- The LAN lease display in `trunk/user/httpd/src/ralink.c:ej_lan_leases()` opened `/tmp/dnsmasq.leases` twice with plain `fopen()`. Because the path is in shared `/tmp`, a substituted symlink could be followed and an attacker-created FIFO could block the HTTPD request thread indefinitely.
- Added a descriptor-based opener using `O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC`, then `fstat()` and require `S_ISREG` before returning. It clears nonblocking mode only after verifying a regular file. The HTTPD wrapper then uses `fdopen()` and closes on failure while preserving the original errno. Both IPv4 and IPv6 lease scans use this wrapper.
- Added host regression for a readable regular file, symlink rejection, nonblocking FIFO rejection, directory rejection, missing/empty/null paths, and FD_CLOEXEC/normal read flags. Local GNU89/Werror/ASan/UBSan run PASS. Dedicated exact-head Actions and XY-C1 target Build/TRX/artifact are pending.
- Networkmap exact host/source workflow #46446335329 PASS on parent `f42ca417`; AI docs #46446335391 failed only because prior handoff omitted `## Active task`, which this checkpoint restores. No hardware L4 claim.

## 2026-11-30 — Finish Networkmap IBOX/NBNS source matcher migration

- The follow-up source checker run on `2eeb7deb` failed at the obsolete ARP cast; correction `305ec7a7` updated that token to `packet_buffer.data`.
- Reviewed all remaining packet-buffer references and found four more stale IBOX/NBNS expectations still referring to the previous `buffer` / `recvbuf` arrays. Updated recvfrom destinations and datagram capacity expectations to match the production union-backed byte members.
- No production code or test semantics changed. Exact-head Networkmap rerun on the resulting SHA is pending. The production-source XY-C1 gate remains associated with `73707513`; no same-SHA Build/TRX/artifact pass is claimed.

## 2026-11-30 — Correct networkmap alignment source matcher

- Exact networkmap run #46444921197 for `16f5e7b371703f67bd9f6b3f02d78be2b89e07b5` compiled and ran all host C regressions successfully, including the zero-initialized ARP/IBOX/NBNS alignment test. Its Python source contract failed at the ARP truncation assertion: it still expected the previous `sizeof(buffer)` spelling, while the aligned production code correctly uses `sizeof(packet_buffer.data)`.
- Updated the checker to match the union-backed buffer and explicitly require the production packet-buffer declaration/data member. No production source or test logic changed in this follow-up.
- Process inventory #46444921299 and AI docs #46444923923 PASS; MiniUPnP UDP #46444921209, select #46444921151, NFQUEUE #46444921138 and 802.1x #46444921120 PASS. Correction-only XY-C1 #46444921177 skipped Build/TRX/artifact. NVRAM #46444921067 was still in progress.
- Exact-head networkmap rerun pending; XY-C1 production-source validation remains tied to #46444454946 on SHA `73707513`.

---

## 2026-11-30 — Initialize networkmap alignment-test fixtures under Werror

- Exact networkmap Actions #46444454911 for source SHA `73707513a48dca1857f833c783208bc1033db75d` passed the signal, daemon identity, lifecycle lock, ARP, fixed-width packet strings, snapshot output, PID file and peer/NBNS tests. The new aligned-wire-buffer fixture failed to compile because GCC's `-Werror=maybe-uninitialized` flagged each uninitialized union local when its `.data` member was passed to the alignment helper.
- Zero-initialize all three test-only union objects and make the source checker require those initializers. Production receive-buffer alignment code is unchanged.
- On parent SHA, Process inventory #46444454947, AI handoff #46444454870, MiniUPnP UDP #46444455097, select #46444455012, NFQUEUE #46444454805 and 802.1x #46444454933 passed. XY-C1 #46444454946 was still installing dependencies before Build/TRX/artifact; NVRAM #46444455336 was still running.
- Corrected host regression and exact-head checks are pending; no new build or target pass is claimed.

---

## 2026-11-30 — Align networkmap wire-packet receive storage

- Defect: networkmap received ARP, ASUS IBOX discovery and NBNS datagrams into plain character arrays, then parsed those bytes through structs containing 16-bit or 32-bit fields. C only guarantees byte alignment for those arrays; strict-alignment MIPS targets can fault on typed accesses even when the datagram length is valid.
- Added union-backed byte buffers aligned by ARP_HEADER, IBOX_COMM_PKT_RES_EX and NBNS_RESPONSE, retaining the existing 64-byte ARP and 512-byte discovery capacities. All three recvfrom/parser paths now use the aligned byte member.
- Added a GNU89/Werror ASan/UBSan regression checking the actual union data-member addresses against each parser type's __alignof__ and verifying unchanged capacities. The networkmap source checker and push/PR workflow pin the three production buffers and execute the new regression; XY-C1 already watches trunk/user/networkmap/**.
- Exact-head networkmap, Process/AI and XY-C1 Build/TRX/artifact Actions are pending at commit creation. No local MIPS toolchain, firmware execution or physical-router L4 is claimed.

---

## 2026-11-30 — Restore roadmap size margin after shared lock slice

- Exact SHA `fc8ec40c4bf600b122ad40a61798d12ee2f7e9ec` passed the dedicated shared POSIX file-lock GNU89/Werror/ASan/UBSan regression (#46443620309), Process inventory (#46443620379), MiniUPnP UDP/select/NFQUEUE (#46443620246, #46443620134, #46443620399) and 802.1x (#46443620376).
- AI handoff check #46443620270 failed because the roadmap reached 131,326 bytes, exceeding its 131,072-byte hard limit. This docs-only follow-up compresses the just-added shared-lock row/priority entry to restore margin and records the exact validation boundary. No production source is changed.
- XY-C1 #46443620321 was still before the detector/build steps; NVRAM #46443620364 and Process lifecycle umbrella #46443620237 were still running. Target Build/TRX/artifact is not yet claimed.

## 2026-11-30 — Shared POSIX file-lock reentrancy and stale PID metadata

- Confirmed a process-wide descriptor leak in `trunk/user/shared/src/bin_sem_asus.c:file_lock()`: each same-process reentry opened the lock inode, detected its PID marker, and returned `-1` without closing the descriptor. Closing that second descriptor would release all POSIX record locks held by the process for the inode, so the old code intentionally retained it; repeated reentry could exhaust the daemon's descriptor table. The PID marker could also falsely reject a free lock after an interrupted process exit and PID reuse.
- Added a process-local active-path registry checked before `open()`, preserving the existing `-1` nested-call contract without another descriptor. The PID marker remains diagnostic only; `F_SETLKW` is the cross-process lock authority. After `fork()`, the child closes inherited registry descriptors because POSIX record locks are not inherited. Path truncation now fails with `ENAMETOOLONG`.
- Added a GNU89/Werror/ASan/UBSan regression for 128 nested attempts with stable FD count, stale same-PID metadata, and parent/child record-lock exclusion. The XY-C1 detector test and push path filter now classify the production shared object as a firmware input. Isolated host execution passed before commit; exact-head shared regression and XY-C1 Build/TRX/artifact Actions are pending. MIPS/uClibc and physical-router L4 are not claimed.

## 2026-11-30 — Correct handoff heading rejected by exact-SHA documentation contract

- The Ralink IAPP signal-safety source commit `53d9a36f551073c7a8d6bb9b216284c430b4ccac` passed its dedicated GNU89/Werror ASan/UBSan regression (#46442304858), Process inventory (#46442304802), Ralink lifecycle host job (#46442304951), 802.1x signal/FD_SET (#46442305105), MiniUPnP UDP (#46442305071) and MiniUPnP select (#46442304818).
- Exact AI handoff workflow #46442304876 failed because the new checkpoint labelled the active section `## Active source fix` rather than the contract's exact `## Active task`. This follow-up restores the required heading and records exact-SHA statuses; no production-source code was changed.
- At correction time XY-C1 #46442304960 was in ccache setup before Build/TRX/artifact; optional IAPP event-log MIPS compile under #46442304951 and NVRAM #46442304910 and NFQUEUE #46442304853 were still running. Target L3 is not claimed until the same source SHA has Build, TRX and artifact all PASS.

---

## 2026-11-30 — Defer Ralink IAPP termination cleanup out of signal context

- Found a signal-safety defect in `trunk/user/ralinkiappd/src/rtmpiapp.c`: SIGINT/SIGTERM invoked `IAPP_SocketClose()` from the handler. That routine walks global descriptor state, closes multiple sockets/pipes and can call `DBGPRINT`/syslog; it also updates ordinary struct state. This can interrupt the event loop during socket processing or re-enter logging.
- The `FlgIsTerminated` field was a plain `BOOLEAN`. It is now represented by `iapp_signal_flag_t` (`volatile sig_atomic_t`); the handler only sets this flag. `IAPP_SocketClose()` now runs after `IAPP_Start()` exits in ordinary task context.
- Moved flag initialization to the beginning of `IAPP_Task()`, before installing SIGINT/SIGTERM handlers. The old initialization at `IAPP_Start()` entry could erase a shutdown request delivered during setup.
- Added GNU89/Werror ASan/UBSan signal-delivery coverage and a static contract enforcing the minimal handler, early initialization and deferred cleanup. Existing XY-C1 path filtering includes `trunk/user/ralinkiappd/src/**`.
- Parent SHA `05818813abab1246f2f3c5c876f8feda9c05448d`: corrected WSDD2 wakeup #46437431373, Process #46437431507, NVRAM #46437431554, AI docs #46437431622 and other host checks passed; production-source XY-C1 Build/TRX/artifact had passed on WSDD2 parent #46436662119. New Ralink regression and same-SHA XY-C1 target validation are pending.

---

## 2026-11-30 — Fix WSDD2 signal-wakeup test fixture include

- Exact run #46436662408 for `b94f924a584ce81f217b5680d8ce9c03e9073ba6` failed before running the policy or source contract: the GNU89 test fixture passed `NULL` but omitted `<stddef.h>`. The production finite-select change was not implicated.
- Added the standard header and strengthened `check_wsdd2_signal_wait.py` to require it, preventing recurrence. Exact-head rerun is pending; no test pass is claimed yet.
- On parent SHA, Process inventory #46436662410, WSDD2 netlink #46436662310, fd_set #46436662158, AI docs #46436662140, hostname #46436662100, async handler #46436662088, MiniUPnP NFQUEUE/select/UDP and 802.1x passed. XY-C1 #46436662119 remained at Build; NVRAM #46436662178 remained in progress.

---

## 2026-11-30 — Close WSDD2 signal check-to-block race

- Found a lost-wakeup race in WSDD2's main loop: `restart` was checked in the `do/while` condition, then the daemon called `select(..., NULL)`. A stop/restart signal in the gap before the syscall set the flag but could not interrupt the subsequent indefinite wait.
- Added a one-second per-iteration select timeout and reset its mutable `timeval` before every wait. The loop now rechecks the signal flag after a bounded wakeup; stop/restart may be delayed by at most one second in this race window.
- Added a GNU89/Werror ASan/UBSan policy test for timeout initialization and reinitialization, plus a source-order contract requiring reset-before-select and a finite timeout. The existing async-signal-safe flag-only handler remains unchanged.
- Parent SHA `c60401191a607aa40bfbb39baf4b95e940c02f21`: WSDD2 hostname #46435759380, async-signal #46435759377, netlink #46435759630, fd_set #46435759286, Process inventory #46435759287 and AI docs #46435759354 PASS; MiniUPnP UDP #46435759408, NFQUEUE #46435759125, select #46435759375 and 802.1x #46435759372 PASS. NVRAM #46435759703 and XY-C1 #46435759629 were still running.
- Exact-head signal-wakeup, Process/AI and XY-C1 Build/TRX/artifact remain pending on the new commit. No local compile or hardware L4 is claimed.

---

## 2026-11-30 — Accept the full Linux hostname boundary in WSDD2

- Found a WSDD discovery edge case in `ip2uri()`: the local array is `HOST_NAME_MAX + 1`, but `gethostname()` was given `sizeof(name) - 1`. On Linux targets with a 64-byte node-name limit, that can reject a legal 64-byte hostname plus its terminator; IPv6 Probe/Resolve reply construction then fails because `ip2uri()` returns NULL.
- Pass the full array size, initialize the buffer, and verify NUL termination before `strdup()`. An unterminated successful result now fails with `ENAMETOOLONG` rather than being read as an unbounded C string.
- Added a GNU89/Werror ASan/UBSan policy regression for a full 64-byte hostname, an unterminated span and invalid arguments, plus exact source-order/path contracts and a dedicated Actions workflow. XY-C1 already filters `trunk/user/wsdd2/**`.
- Parent main SHA `d5747137bf9d4115e8245e473b014f497c8693d3`: WSDD2 async-signal safety #46434971534, WSDD2 fd_set #46434971594, WSDD2 netlink #46434971700, Process inventory #46434971912, NVRAM #46434971816, AI docs #46434971562, MiniUPnP select #46434971813/NFQUEUE #46434971788/UDP #46434971633 and 802.1x #46434971622 all PASS. XY-C1 #46434971554 remained IN_PROGRESS.
- Exact-head hostname policy, Process/AI checks and XY-C1 Build/TRX/artifact are pending on the new commit; no local or hardware test is claimed.

---

## 2026-11-30 — Keep WSDD2 signal handling async-signal-safe

- Found a termination/restart stability bug in `trunk/user/wsdd2/src/wsdd2.c`: the SIGINT/SIGHUP/SIGTERM handler called `strsignal()` and `DEBUG()`. The DEBUG macro performs stdio writes (`fprintf()`/`putc()`) and `syslog()` while executing asynchronously; interruption of another libc/logging operation could deadlock or corrupt process state.
- Reduced the handler to the existing `volatile sig_atomic_t` state updates only. SIGHUP still requests a service restart (1); SIGINT/SIGTERM still request termination (2). No signal-time logging or non-async-signal-safe helper remains.
- Added an exact source-contract regression for the handler body and signal registration plus a dedicated push/PR workflow. XY-C1's existing `trunk/user/wsdd2/**` production-input trigger already covers the changed source.
- Parent main SHA `5f2392a54d088d0e6f06d21dd46a2c9cc4c12ec4`: DHCPv6 IA regression #46434234461 PASS; Process inventory #46434234554 PASS; AI docs #46434234938 PASS; WAN DHCP #46434234454, 802.1x #46434234478, MiniUPnP UDP #46434234476, NFQUEUE #46434234460 and select #46434234365 PASS. NVRAM #46434234501, USB storage #46434234469 and XY-C1 #46434234465 were still running at last poll.
- Exact-head WSDD2 signal-safety/Process/AI/XY-C1 runs are pending on the new commit. No local test/build or physical router L4 is claimed.

---

## 2026-11-30 — Keep DHCPv6 IA cleanup alive when the interface disappears

- Found a fatal cleanup path in BusyBox DHCPv6: `ifaddrconf()` called `xioctl(SIOGIFINDEX)`; its fatal wrapper terminated dhcp6c when an interface disappeared before IA address removal, bypassing the normal cleanup/retry state machine.
- Replaced the fatal lookup with checked `ioctl()`. ENODEV/ENXIO counts as completed only for address removal, because deleting the network device removes its associated addresses; address addition and other failures still return an error. The same rule handles disappearance between the index lookup and address-delete ioctl.
- Added GNU89 regression coverage for pending removal after device disappearance, for rejected add operations, and for retaining genuine failures. Strengthened the static source checker to reject the fatal lookup and require checked error handling before the interface index is consumed.
- Parent SHA: `cbbf255a127c289971f9f895bf713ec865f86ae5`. This slice requires exact-SHA DHCPv6 policy/source workflow plus Process inventory/lifecycle, AI handoff and XY-C1 Build/TRX/artifact checks. No local checkout or physical router test was available.

---

## 2026-11-30 — Decode /proc/mounts escapes before building storage symlink targets

- Found a user-visible storage-path defect: Linux emits whitespace and backslashes in `/proc/mounts` as octal escapes (`\\040`, `\\011`, `\\012`, `\\134`). The shared mount parser correctly preserved the encoded token for the generated NFS exports file, but `create_mp_link()` reused it as a literal filesystem path. A USB volume mounted under `/media` with a space (for example `/media/USB Disk`) was therefore tested/linked using the nonexistent literal pathname `/media/USB\\040Disk`, so storage-backed app links could fail despite a healthy mount.
- Added strict decoding for the four procfs-defined mountpoint escapes and apply it only at the filesystem-path boundary. The NFS exports writer continues using the escaped textual mountpoint, preserving its record syntax. Invalid/truncated/unsupported escape sequences and output truncation fail closed.
- Added GNU89 ASan/UBSan coverage for spaces, tabs, newlines, backslashes, normal paths, malformed/unsupported escapes and bounds; the storage-hotplug and Process static contracts require decode-before-`snprintf` for media link targets.
- Parent SHA `906cb91d3016b73e6c73cce15d108d9af646a13a`: DHCPv4 listener-refresh #46431049141 PASS; Process inventory #46431048754 PASS; AI docs #46431048797 PASS; Process lifecycle #46431048874 PASS; WAN DHCP callback #46431048832 PASS; udhcpc script status #46431048962 PASS; NVRAM #46431048824 PASS; 802.1x #46431048805 PASS; MiniUPnP NFQUEUE #46431048925, UDP #46431049034, select #46431048838 and USB hotplug #46431049123 PASS. XY-C1 #46431048733 on that same parent was still building (Build in progress; TRX/artifact pending). THIS new commit's Actions are pending.
- No local checkout/host execution or physical router L4 was available.

- Exact SHA storage-hotplug run #46433346024: the new NFS mountpoint C regression (step 31) compiled and passed; all prior storage regressions passed. The final source-contract step failed with `NameError: root is not defined` because that workflow script uses `rc_dir`. THIS follow-up changes only the two paths to the existing `rc_dir` alias; the Process checker uses its independently defined `root` correctly.
---

## 2026-11-30 — Reopen udhcpc listener after bridge ifindex changes

- Found a DHCPv4 receive-path consistency bug in BusyBox udhcpc: after a select timeout, the client re-reads the configured interface and updates client_config.ifindex, then sends raw discover/rebind traffic using that new index. The existing AF_PACKET listener was not recreated, however, and remained bound to the old ifindex; a bridge/device recreation or membership transition could therefore make offers/replies invisible while outbound frames use the new device identity.
- Capture the prior ifindex before the refresh. When an active RAW or KERNEL listener sees an index change, close and recreate that listener through change_listen_mode(listen_mode); LISTEN_NONE is deliberately left closed. This also refreshes the UDP socket's SO_BINDTODEVICE association if the same interface name was recreated with a new kernel index.
- Added a focused GNU89/Werror ASan/UBSan policy fixture for active/inactive listeners and changed/stable indexes, plus a source-order contract proving rebind occurs after interface refresh and before the state machine sends/retries. XY-C1 path filters already include udhcp/dhcpc.c.
- Parent SHA d389a5ee5a27d9fdb0a2322ce8edc433de014514: Firefly #46429879018, Process lifecycle #46429878886, Process inventory #46429879053, AI handoff #46429878602, NVRAM #46429878582, MiniUPnP UDP #46429878583, NFQUEUE #46429878539, select #46429879362 and 802.1x #46429878799 PASS. XY-C1 #46429878889 was still pending Build XY-C1; TRX/artifact not yet run. Exact-head tests for this commit are pending.
- No local checkout/host execution or physical router L4 was available.

---
## 2026-11-30 — Keep Firefly legacy config out of an untrusted target path

- Found a startup ordering defect: `run_itunes()` accepted `mkdir(conf_path)` returning `EEXIST` without proving that `/etc/storage/firefly` was a real directory, then used pathname-based `rename(conf_old, conf_new)` before the publisher's no-follow parent-directory check. If the target parent was a symlink, that privileged rename could modify a file outside the intended config directory.
- Removed the pre-publication rename. The publisher now chooses the existing destination as its source, falling back to the legacy config only when `lstat(destination)` reports `ENOENT`; it then pins the destination parent with the shared no-follow directory traversal before reading the source or staging the replacement. Existing destinations take precedence, and a failed publication leaves the legacy source intact.
- Added Firefly regression cases for legacy-source fallback, destination precedence, and symlinked-parent rejection with the legacy input preserved. Process and dedicated Firefly workflow source contracts now lock the ordering.
- Exact-head Firefly, Process, AI handoff and XY-C1 Build/TRX/artifact Actions for this commit: pending. The preceding Process workflow #46426411811 passed on `e701fe694ce318b0bfec278b52ceb493aa24c1e8`; XY-C1 #46425036839 completed successfully on production SHA `d0d0672f662c0fd8aee1d45d04a00d0ce02fab17`, subject to the recorded step verification in the handoff.
- No local checkout/host execution or physical router L4 was available.

- Exact-head follow-up: Firefly run #46428127909 passed the GNU89/Werror ASan/UBSan C regression and failed only in the inline Python contract: it referenced `updater` before assignment and still searched for the old direct-publisher symbol. This workflow-only correction moves the assertion after extraction and checks the legacy-aware publisher call. AI docs run #46428128041 exposed a missing literal required by the handoff validator; the mandate now includes `one atomic main commit`.
- Follow-up: Firefly exact run #46428590138 passed after fixing the inline checker ordering. A focused review then caught a migration-compatibility edge case: `lstat()` treats a dangling destination symlink as present, whereas the prior existence check followed the leaf and considered it absent. Source selection now uses `stat()` (read-only); the descriptor-relative publisher still rejects symlinked parent components and atomically replaces the leaf. A regression proves legacy fallback through a dangling destination symlink. AI docs run #46428589887 failed only because the handoff lacked the required exact `Before context exhaustion` phrase; it is now present.
- Follow-up: after a successful legacy fallback publish, the old entry is now removed through a pinned no-follow parent descriptor and the source directory is fsynced; failed publication still leaves the legacy file untouched. The regression verifies both successful cleanup and preservation when a symlinked target parent rejects publication.
---

## 2026-11-30 — Quote AliDDNS retry cooldown lock paths

- `aliddns_restart()` split a configured cooldown-lock pathname containing blanks: `[ -f $relock ]` treated the words as separate test operands, and `cat $relock` likewise lost the single pathname. The resulting false miss could bypass the active cooldown gate and continue into retry-state mutation.
- Commit `6f3f2a332fce1e6ea18f79ae883e7528ac305d0e` quotes the existence test and both content reads. The lifecycle regression creates a retry-lock path containing spaces, verifies `cat` receives one exact argument, and makes NVRAM writes fail if the cooldown gate is missed. The static source contract now requires both quoted forms.
- Exact AliDDNS workflow #46423052492 PASS; logs include `AliDDNS retry cooldown preserves retry-lock paths containing spaces: PASS`. HTTPD security #46423052487 and Process inventory #46423052575 PASS. XY-C1 #46423052600 is still at Build; TRX/artifact pending at this checkpoint.
- MTD private-stage source fix `8502322a7aba763a719247fdc3604d8ca475455b` uses `candidate="${prefix}.stage.$$.${attempt}"` and cleanup `pid_suffix=".stage.$$."`. Static checker fix `2e0953324cf564773720fca1ad977420d6c29170` expects the exact PID-bearing suffix. USB storage #46421811672 PASS; production-source XY-C1 #46421077658 PASS including Build, TRX verification and artifact upload (L3). The checker-only XY #46421811901 skipped those production steps.
- PR #1 CA/HMAC work is already imported in `74b66ff960457379518d13c723c44a3515e6a228`; bounded HMAC I/O follow-up `2e87df72c5905f7aaa8dd54b6f5b17b68554fdbf` passed exact AliDDNS #46132321082. Do not re-port or develop on the closed PR branch.

---
## 2026-11-30 — Bind MTD private staging directories to the creating process

- USB storage hotplug run #46418808320 on source `9fcb32ef` failed after all earlier SmartDNS, MTD, and storage tests passed. The failing second command was the private-stage cleanup regression: `func_mk_private_stage_dir` created names ending `.stage.$.<attempt>` (literal dollar) while `func_remove_private_stage_file` only intended cleanup to accept this process's PID and the test expected `.stage.$$.<attempt>`.
- Added a focused regression that sources both helpers, validates allocator PID binding, rejects a foreign PID and an out-of-range suffix, then removes a stage created by the real allocator. The initial source-string edit did not expand `$$` as intended; exact follow-up testing caught and corrected that defect.

---

## 2026-11-30 — Finalize p910nd test correction and refresh exact CI checkpoint

- The p910nd source change `2e19995` returns immediately after `show_version()`; exact regression #46416850445 initially failed only because the test program was named `p910nd-version` while the daemon reports argv[0]. The test-only correction landed as `b7252a6`; exact rerun #46417107951 PASS.
- LPRng source SHA `557845b` reached L3: XY-C1 #46415376371 completed Build XY-C1, TRX verification and artifact upload successfully. NFS source SHA `d2b93f7` XY #46416365728 and p910nd source SHA `2e19995` XY #46416850494 were still building at last poll.
- Restored the exact handoff contract headings required by `check_ai_handoff_docs.py` after #46416691381 exposed the mismatch. The next AI docs Action must confirm this correction.

---

## 2026-11-30 — Pin and verify the NFS-utils build archive

- The NFS-utils 2.6.1 recipe disabled TLS certificate verification and skipped all archive integrity checks for both preexisting and downloaded tarballs.
- Removed `--no-check-certificate`, pinned the kernel.org SHA-256 from its signed `sha256sums.asc`, and added a downloader that validates cached archives on every build and verifies a private same-directory temporary download before atomic replacement.
- Focused shell regression covers valid cache reuse, corrupt cache replacement, failed digest preserving the old archive, symlink-target preservation and special-file rejection. Exact SHA `d2b93f7` NFS integrity workflow #46416365893 PASS; XY-C1 #46416365728 still pending at checkpoint.

---

## 2026-11-30 — Prevent LPRng root status-file symlink and hard-link clobbering

- lpd.c wrote /var/state/parport/svr_status and /var/state/printstatus.txt through privileged fopen(path, "w"). A pre-created symlink could redirect the root daemon's truncating write; hard links and special files were also not checked.
- Added a shared no-follow status opener that validates parent-directory and leaf ownership/type/link count/write permissions, opens nonblocking, and truncates only after validation. All session/reaper and printer-status paths use it and log write/close failures.
- Focused exact-SHA LPRng workflow #46415376695 PASS: GNU89/-Werror ASan/UBSan regression plus source integration contract. Same-SHA XY-C1 #46415376371 remained in progress at checkpoint; no L3/L4 claim.

---

## 2026-11-30 — Correct USB modem stop checker and required handoff heading

- Exact parent main SHA: `f47edd3652f594c5dc9f41838879e8c9dafdb373`. USB identity #46412752870 passed all preceding runtime/compiler steps and failed only because the stop-contract body extractor matched an earlier call site; anchor it to the function-definition newline as done for the NDIS selector. AI handoff docs #46412752986 also required the exact next-action heading, which is now restored.
- Process lifecycle #46412752879 and companion 802.1x, firewall, WAN route and MiniUPnP checks passed on the parent SHA. XY-C1 #46412752775 was still running; this checker/docs repair does not change firmware sources.

---

## 2026-11-30 — Align USB modem metadata checkers with ENOENT-only fallback

- Exact parent main SHA: `15ed6b54adcbe333ccf6c460b985482328a437e4`. USB modem identity run #46411766134 compiled and executed all GNU89 modem node/identity regression binaries successfully, then failed because the new static checker extracted the earlier call site instead of the `get_modem_ndis_ifname()` definition before asserting its success errno reset.
- Exact XY-C1 run #46411766188 and Process lifecycle run #46411766720 reached the same stale assertion in `check_modem_wan_start_status.py`, which still expected every metadata read error to be skipped. The implementation now permits fallback only for confirmed ENOENT and propagates all other errors; update the contract to assert that behavior rather than weakening the production path.
- This slice changes checker expectations only; the preceding production source and GNU89 policy regression remain unchanged. The XY-C1 job failed before Build/TRX/artifact steps, so firmware L3 and hardware L4 are not verified. Re-run the exact-head USB, Process and XY-C1 checks after this correction.

---

## 2026-11-30 — Propagate unreadable USB modem node metadata

- Parent main SHA: `e7651571b375c7aceab7202375910acc69fb0b93`.
- Defect: `find_modem_node()` treated every nonzero metadata status as a missing node. Corrupt, symlinked, permission-denied or I/O-failed records could therefore be silently bypassed by preferred-node, RAS tty-family and NDIS wwan/weth fallbacks; NDIS readiness/start and stop also collapsed uncertain state into ordinary absence.
- Added an explicit status classifier: only `ENOENT` authorizes fallback; other positive errno statuses propagate and negative helper results normalize to `EIO`. Preferred-node retry, RAS ttyUSB fallback and NDIS weth fallback now occur only on confirmed ENOENT.
- Propagate non-ENOENT NDIS metadata errors through WAN start configuration, NDIS launch and stop. A missing kernel interface remains ordinary `ENOENT`; an uninspectable metadata set no longer reports a successful no-op stop. RAS startup log wording now covers all metadata errors.
- Added GNU89 policy regression coverage for ENOENT, EINVAL, EPERM, ELOOP, EIO and negative statuses, plus source-contract assertions for fallback/propagation boundaries. Existing USB modem identity workflow watches the changed files. Exact-head Actions pending; no hardware verification claimed.

---

## 2026-11-30 — Compare the exact AP relay PID path without string ambiguity

- Parent main SHA: `67e4af361b35d542dcbaf1cbae6d5f120fd48996`.
- The previous checker correction still emitted one dollar sign before the retry separator dot, while the production shell path contains `$$` for PID. Build the expected string using `chr(36) * 2` and a separate suffix dollar to make the check exact and unambiguous.
- Exact-head Process/AI and companion workflows were in progress; the corrected source contract must be verified on its own SHA.

## 2026-11-30 — Match exact AP relay staging PID template

- Parent main SHA: `5d8a3b32e112e7c66a6cb29c7f3a04c993fc8ec3`.
- Process run `#46411091273` executed the AP relay runtime regression successfully but failed the source checker: the production directory uses `stage.$$.$_ap_stage_attempt`, while the checker expected only one `$` before the dot.
- Replace the assembled fragment with an exact literal comparison of the complete shell template. No production logic changed; exact-head Process Actions must validate the correction.

## 2026-11-30 — Correct AP relay checker PID-pattern delimiter

- Parent main SHA: `4296fe437a86f3d02eb4d01879d23d5eda0de757`.
- Exact Process run `#46410033426` passed the AP relay runtime and surrounding integration checks but failed its static assertion at `scripts/check_process_lifecycle_integration.py:2978`.
- The production helper names its exclusive staging directory `.ap-script-config.stage.$$.$_ap_stage_attempt`; the checker assembled the expected string without the separator dot after the PID. Correct only the source-contract expectation; production staging logic and runtime tests are unchanged.

---

## 2026-11-30 — Correct AP relay checker PID-pattern assertion

- Parent main SHA: `ece61c69d87fbc33efa57edd1f1a2cdbb32ef153`.
- The AP allocator source matcher added in the preceding checker repair must match the shell's literal `$$` process ID marker. Correct the Python assertion by concatenating the dollar characters explicitly rather than storing the incomplete single-dollar pattern.
- Exact Process umbrella and AI handoff runs on the parent SHA were still pending. No local execution or firmware/hardware validation is claimed.

## 2026-11-30 — Repair stale AP relay Process checker and handoff contract

- Parent main SHA: `280ae9513ff1e3a2a995237220bae51616b78e41`.
- Exact Process regression `#46408502545` failed only after the AP relay runtime tests passed: `check_process_lifecycle_integration.py` still asserted the old `mktemp` template although `ap_create_private_config_stage_file()` now reserves one of 16 private directories with exclusive `mkdir`, `umask 077`, no-clobber file creation and mode 0600.
- Replace that stale assertion with checks for the live allocator invariants and its test's deliberate `mktemp` failure stub. Entware private staging also passed in that same failed umbrella job; Process inventory `#46408502508` passed.
- Restore the literal `## Current repository state` handoff heading required by `check_ai_handoff_docs.py`, and record exact parent-SHA Actions still in progress. No local test, XY-C1 completion or hardware L4 claim.

## 2026-11-30 — Include Redsocks firmware sources in XY-C1 validation trigger

- Parent main SHA: `7dd858da2b72b92f0c297fa1ef14e8c807fb4217`.
- The Redsocks country-zone firmware fix passed its dedicated host lifecycle/source-contract workflow `#46408886617`, but the XY-C1 workflow did not trigger because its push path filter omitted `trunk/user/redsocks/**`.
- Add the package source tree to the XY-C1 push path list. This makes subsequent Redsocks source changes request the same-target firmware build/TRX/artifact validation. The workflow currently has `push` and manual `workflow_dispatch` triggers (no `pull_request` trigger), so no nonexistent PR filter was added.
- The workflow-file change itself is in the existing XY-C1 watched path list and should trigger an exact-head run; L3 remains unverified until Build, TRX verification and artifact upload all PASS on one SHA.

---

## 2026-11-30 — Remove Redsocks country-zone dependency on disabled BusyBox mktemp

- Parent main SHA: `b3e5ccb4d0378a619238d273bfcbff1d9eb448f2`.
- Confirmed `trunk/configs/boards/busybox.config` has `# CONFIG_MKTEMP is not set`, while `func_iptables()` invoked `mktemp "$REDSOCKS_DIR/.cn.zone.XXXXXX"`. Host Bash tests did not expose this firmware incompatibility.
- Replace it with a 16-attempt exclusive sibling-directory allocator using `umask 077`, a mode-0600 file and bounded cleanup. Validate storage/cache paths and reject symlink/special cache entries.
- Move destructive `func_clean()` until after the replacement country-zone cache has been downloaded, validated and atomically published. A partial/failed transfer now preserves the currently active firewall chain and jumps.
- Extend the regression to force `mktemp` failure if called, assert no call occurred, and seed an existing firewall rule/chain that must survive a failed partial download. Exact-head Redsocks/Process/AI and XY-C1 verification pending.

---

## 2026-11-30 — Confine Entware bootstrap staging and cleanup to /tmp

- Parent main SHA: `6f0e3152e9b9ab8f2c7782b97597ab3bda94d1a3`.
- Exact Process lifecycle run `#46407940740` failed in `optware_bootstrap_policy.sh`: the allocator accepted a nested directory below `/tmp/optware-bootstrap-test.*`, and cleanup lacked the corresponding fixed-parent boundary before privileged recursive removal.
- Restrict both creation and cleanup to the exact `/tmp` parent. Move positive retry/exhaustion tests to `/tmp/entware-bootstrap`; verify that nested allocation and cleanup are rejected without removing the nested sentinel.
- No local checkout was available. The new exact-head Process regression/source contract and XY-C1 validation must be checked on the resulting main SHA; no L3/L4 result is claimed.

## 2026-11-30 — Restrict MTD private-stage cleanup to owned attempts

- Parent main SHA: `74bbc8a8ae64769e93fe12212b7c4b2090621f19`.
- Tighten MTD stage-file cleanup to accept only names ending in the current shell PID and allocator attempt 0–15, matching the stage allocator's exact namespace. A foreign process can no longer nominate a similarly named directory under a writable storage parent for root cleanup.
- Add a focused host regression that creates foreign-PID and out-of-range directories with sentinel files, verifies cleanup rejects them without deleting contents, and confirms the current process can remove a valid stage.
- Register the regression in the storage-hotplug workflow and extend the static source contract.

---

## 2026-11-30 — Bind AP relay staging cleanup to its creating process

- Parent main SHA: `87ccc1d1e87ddeb07e6997d15c2eab7fd2f0dc73`.
- Narrow the AP relay cleanup helper to accept only stage paths carrying the current shell PID and allocator suffix 0–15, in addition to its fixed `/tmp` location and no-symlink checks.
- Extend the regression to reject foreign-PID and out-of-range paths. This prevents privileged cleanup from recursively acting on a similarly named directory planted by another process in shared `/tmp`.

---

## 2026-11-30 — Align AP relay regression with no-replace config publication

- Parent main SHA: `9e979c6e8aa6f49f51575772906a034c32232488`.
- Exact Process lifecycle run `#46407052287` failed at `ap_script_lock_cleanup.sh`. The AP publisher now rejects every pre-existing destination to retain race-safe hard-link no-replace semantics, but the legacy fixture still attempted successful writes over the previous test's existing file.
- Keep the no-replace assertion. Remove only the test-owned output between independent successful publication cycles, while retaining the existing "stage allocation exhaustion preserves the published config" check.

---

## 2026-11-30 — Refresh cross-session developer handoff

- Snapshot parent main SHA: `47deca19f4e7f2afb2957cb175759be9cce8d037`.
- Backup branch SHA: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Recorded exact-SHA Actions state for the snapshot parent:
- 802.1x event-loop signal and descriptor safety (#46407052425): success
- MiniUPnP select descriptor bounds regression (#46407052468): success
- XY-C1 Firmware Validation (#46407052368): in_progress
- Process lifecycle inventory - 47deca19f4e7f2afb2957cb175759be9cce8d037 (#46407052287): success
- Process inventory and lifecycle fail-closed regression (#46407052307): failure; failed jobs: process-lifecycle-regression
- MiniUPnP UDP datagram receive framing regression (#46407052359): success
- MiniUPnP NFQUEUE SSDP packet framing regression (#46407052363): success
- AI handoff documentation contract (#46407052245): success
- Preserved all four required handoff headings and wrote a concrete first action for the next session. No production source changed in this handoff commit.

---

## 2026-11-30 — Assert Entware stage cleanup stays within /tmp

- Parent main SHA: `6d05fb37abd548527c09b1221ffdd0ec925a120e`.
- Strengthen the bootstrap regression for the fixed `/tmp` staging parent: check all 16 exhausted candidate paths are absent and reject allocator requests whose parent is outside `/tmp`. The source contract now enforces both creation and cleanup parent guards.

---

## 2026-11-30 — Preserve AP relay publisher no-replace semantics

- Parent main SHA: `31e4efec328ebef2711a9c8b24a313a47223b234`.
- Review of the original AP helper showed publication was intentionally no-replace: its final `ln` failed if the destination already existed. The mktemp migration had introduced an unnecessary pre-publication `rm` of an existing regular target, changing that contract and creating a data-loss window.
- Restore fail-closed no-replace behavior: reject any pre-existing target and retain hard-link creation as the race-safe final publication operation. Add a regression that proves an existing configuration remains unchanged.

---

## 2026-11-30 — Run PID-reuse regression against the synthetic procfs inventory

- Parent main SHA: `ce6f2edf1888a533a50d68dec3d99c7869e6ce0d`.
- Exact AliyunDrive run `#46406290153` still failed the updated PID-reuse assertion: the test used the host `/proc`, where its synthetic PID 12345 directory does not exist. The scanner therefore could not observe the fake process and final revalidation detected the generation change earlier (read 3, not read 5).
- Point this specific PID-reuse scenario at the already prepared synthetic proc root, so the scanner sees the pidof-reported process and exercises the intended post-scan revalidation path. Restore `ALD_PROC_ROOT=/proc` immediately afterward. The test continues to require UNKNOWN and zero signals.

---

## 2026-11-30 — Align HTTPD workflow restore checks with the MTD private-stage helper

- Parent main SHA: `6d5b273203fc64eae5e4fea526cfb2bac0a19024`.
- Exact HTTPD workflow run `#46405181231` failed in its embedded source checker at the obsolete assertion requiring `mktemp -d` for storage restore staging.
- The production restore path now allocates the same-filesystem private sibling directory through `func_mk_private_stage_dir()` because firmware BusyBox disables `CONFIG_MKTEMP`. The dedicated storage checker already asserts the new helper; update the duplicate HTTPD workflow assertions to cover its bounded 16-attempt, umask-077, non-symlink-parent allocation and the restore staging call.
- Static checker correction only; MTD source and restore transaction behavior are unchanged. Exact-head HTTPD workflow verification pending.

---

## 2026-11-30 — Expect UNKNOWN when post-scan revalidation detects PID reuse

- Parent main SHA: `5147e0bd5b04e5ce1fb9cf6e77756ae443020afc`.
- Exact AliyunDrive run `#46405713126` passed launcher syntax, QEMU daemon CLI compatibility and pre-provisioned lock tests, then failed at the existing PID-reuse signal regression.
- The successful-`pidof` path adds a full procfs inventory and a final revalidation pass. The reused-PID fixture therefore detects the changed generation at read 5 (after the original four scan reads), correctly returning UNKNOWN before any signal. Update the test to require that fail-closed result and assert the signal counters remain zero; do not weaken production revalidation.
- The partial-success inventory case completed before the PID-reuse assertion. This test-only correction requires a new exact-head AliyunDrive run.

---

## 2026-11-30 — Correct newline escapes in newly added BusyBox stage allocators

- Parent main SHA: `a2ef4a66d6d7e1ba21c87ccaccc19e0b9937903a`.
- Static review found the AP relay and Entware stage helpers (and their host regressions) emitted a literal backslash-n in `printf` output instead of a line terminator. The command-substitution result would therefore contain an invalid staging path on firmware, despite the private directory/file being created correctly.
- Correct the `printf` format and test fixture strings to use an actual newline escape. No allocation policy or retry/cleanup behavior changed.

---

## 2026-11-30 — Reconcile successful partial pidof results with the full AliyunDrive process inventory

- Parent main SHA: `fc7a998b4e591ac5fe5e7e0556b9808309164971`.
- Defect: `ald_process_state()` only scanned procfs when `pidof` reported ABSENT. A successful but incomplete `pidof` result was treated as the complete process set, so stop could signal the visible instance and report success while a second same-executable daemon with the truncated comm prefix remained alive.
- On the successful-`pidof` path, require the existing bounded procfs scan, revalidate the pidof-visible PID generations and executable identity after the scan, merge exact executable/UID-bound identities without duplicates, and reject generation conflicts as UNKNOWN.
- Extend lifecycle regression with a successful partial-`pidof` fixture exposing only PID 12345 while procfs also contains a second matching executable PID 23456; assert inventory contains both and exact-PID TERM reaches each once. The source checker requires the reconciliation contract. Exact-head AliyunDrive/Process/AI-doc/XY-C1 checks pending; no device L4 claim.

---

## 2026-11-30 — Remove Entware bootstrap dependency on disabled BusyBox mktemp

- Parent main SHA: `912e2513772bb5ede90525ac9224ae2677f9af15`.
- Defect: the privileged Entware bootstrap required and invoked BusyBox `mktemp -d`, but this firmware configuration disables `CONFIG_MKTEMP`. A fresh `/opt` install would stop before downloading the pinned HTTPS installer.
- Move private bootstrap staging into the installed policy helper: exclusive sibling-directory `mkdir`, umask 077, 16 bounded attempts and strict stage-name cleanup. The updater now requires `mkdir`/`rm`, not `mktemp`, and uses the checked cleanup helper in its exit trap.
- Extend the policy regression to make `mktemp` unavailable after sandbox setup, verify 0700 mode and cleanup, inject one retry, test exhaustion and reject an untrusted cleanup name. Update the source-contract checker.
- Process/XY-C1 exact-SHA Actions pending; no live Entware installation or router L4 test is claimed.

---

## 2026-11-30 — Remove AP relay config writer dependency on disabled BusyBox mktemp

- Parent main SHA: `e7a2d0bc8cc49b88bfbc44cb9a924938aaff11f7`.
- Defect: both embedded copies of `ap_publish_tmp_config()` called BusyBox `mktemp` for privileged AP relay config publication. The firmware BusyBox config disables `CONFIG_MKTEMP`, so AP profile refresh would fail on the production image.
- Replace mktemp with bounded (16 attempts) exclusive sibling-directory allocation under `/tmp`, umask 077, a no-clobber mode-0600 file and checked file/directory cleanup. Preserve destination allowlisting and hard-link no-replace publication.
- Extend `ap_script_lock_cleanup.sh` to make mktemp unavailable after test sandbox creation, inject one transient mkdir collision and verify retry, test 16-attempt exhaustion, and assert no stage directory/file leaks.
- Exact XY-C1 build/TRX/artifact and AP regression status are pending on the new commit; no physical-router L4 result is claimed.

---

## 2026-11-30 — Restore required handoff validator headings

- Parent main SHA: `d9ed7d9b64badb30d7712a6c83c55ee601fdd272`.
- Exact AI handoff workflow `#46404324298` failed because the checkpoint refresh replaced the validator's required literal section headings (`## Current repository state`, `## Active task`, `## Verification boundary`, `## Exact first action for the next GPT`) with equivalent but non-matching headings.
- Restore those required headings while keeping the new active SHA and exact test status. This corrects the documentation contract only; no production source changes are included.

---

## 2026-11-30 — Target MTD default-mode failure injection after secure staging

- Parent main SHA: `235bdfc720e9f61b49876feebc7761f05b877ec6`.
- The diagnostic run for storage-hotplug `#46403747199` isolated the failure to the chmod-injection case. The production writer correctly creates every stage as mode 0600 before later changing executable defaults to mode 0755; the fixture had injected failure for every chmod of the target's stage path, so it rejected the required secure 0600 creation and never reached the behavior under test.
- Restrict the mock failure to the later `chmod 755` publication call. This is test-only; no production source is altered. Exact-head storage run will verify both host-shell and firmware BusyBox ash cases.
 
---

## 2026-11-30 — Preserve MTD fill regression diagnostics on failure

- Parent main SHA: `f1a016c4269029be6c2c83e04092f889207d3f88`.
- Exact storage-hotplug job `#46403165011` still failed in `mtd_storage_fill_safe_paths.sh` after all preceding storage checks passed. Its test suppresses the child command's output and its EXIT trap immediately deletes the logger capture, so GitHub Actions exposes only exit code 1 and no failing scenario.
- Record the active test case and print the captured storage log before sandbox cleanup on failure. This is a test-observability change only; no production behavior is changed. Next exact-head run must identify whether the host or firmware BusyBox ash pass fails before attempting a source repair.
 
---

## 2026-11-30 — Remove reset_ss template generation dependency on disabled mktemp

- Parent main SHA: `df683cca4fd2cf7f2a7edd51c170816293a41b39`.
- Defect: `reset_ss.sh` allocated its same-directory temporary startup script with BusyBox `mktemp`, but the firmware config disables `CONFIG_MKTEMP`; storage reset/default seeding could therefore fail before publishing `start_script.sh`.
- Replace the file allocator with a 16-attempt exclusive sibling-directory allocator, mode-0700 directory and mode-0600 no-clobber file. Publish by same-filesystem rename and remove the now-empty private directory; EXIT cleanup checks both staged file and directory.
- Extend the deferred-template regression to make `mktemp` unavailable after its sandbox setup and update the storage source checker. Exact-SHA storage and XY-C1 Build/TRX/artifact Actions pending; no device L4 claim.

---

## 2026-11-30 — Correct stale automount source-contract assertions

- Parent main SHA: `887ca0234df89235169b30fa7f1f7c58981cd2c9`.
- The storage-hotplug workflow already verifies that the production automount script has no `mktemp` dependency and checks its bounded private-directory allocator, mode-0600 file and cleanup policy. Three older assertions later in the same contract still required the removed FAT/NTFS/ext `mktemp` calls, causing the exact-SHA storage job to fail after the implementation was corrected.
- Remove only those obsolete negative-direction assertions; retain the positive staging contract. No production code changed in this checkpoint.

---

## 2026-11-30 — Remove MTD storage transactions' dependency on disabled mktemp

- Parent main SHA: `14ca5acd2b3f15063c65aee3f1072a13635d95ee`.
- Defect: MTD boot load, backup inventory, restore staging and first-boot default-file creation called BusyBox `mktemp`, although firmware config disables `CONFIG_MKTEMP`. This could prevent storage recovery, persistence, restore or default seeding on production firmware.
- Add bounded (16 attempts) exclusive sibling-directory staging with mode 0700 directories, no-clobber mode-0600 files, same-filesystem placement and checked cleanup. Replace all four production call sites; preserve transaction ordering and rollback.
- All six MTD transaction regressions disable `mktemp` after sandbox setup. The source checker enforces no production dependency and the allocator/cleanup contract.
- Exact storage-hotplug and same-SHA XY-C1 Build/TRX/artifact Actions pending. No physical-router L4 result is claimed.

---

## 2026-11-30 — Remove automount checker dependency on firmware-disabled mktemp

- Parent main SHA: `0dd86abb529473af8fe963aa854c040ad04004e9`.
- Defect: FAT, NTFS and ext filesystem-checker result logs used BusyBox `mktemp`, but the shared firmware BusyBox configuration disables `CONFIG_MKTEMP`. With automatic checking enabled, supported volumes could be rejected before the checker or mount operation ran.
- Replace all three calls with a common private sibling-directory allocator using exclusive `mkdir`, `umask 077`, 16 bounded retries and a no-clobber mode-0600 file. Publication stays on the same filesystem; checked cleanup removes staged files/directories after success and failure.
- Extend the mount-owner regression and source contract: `mktemp` is unavailable after host workspace setup, a transient allocation failure exercises retry, allocation exhaustion fails closed after 16 attempts, and publish/failure paths verify stage cleanup.
- Exact storage-hotplug and same-SHA XY-C1 Build/TRX/artifact validation are required. No physical router or USB filesystem L4 result is claimed.

---

## 2026-11-30 — Replace firmware-disabled mktemp in privileged default seeding

- Parent main SHA: `f3206bb30b7778d3e15103928462cb25e3ec042b`.
- Defect: `copyscripts.sh:seed_storage_file()` used the BusyBox `mktemp` applet even though the XY-C1 firmware configuration explicitly disables `CONFIG_MKTEMP`. First-boot/default-file publication therefore failed on the production image and propagated a degraded boot-preparation status.
- Replace file-level `mktemp` with at most 16 exclusive sibling-directory allocations using BusyBox `mkdir` under `umask 077`. Create the stage file with noclobber, retain same-filesystem hard-link/no-replace publication, and clean the staged file and private directory on copy, chmod, publish and allocation failures.
- Extend the existing copyscripts host regression to make `mktemp` unavailable, verify mode-0700 stage directories, bounded allocation exhaustion, successful publication and cleanup after source-copy failure. Extend the AliDDNS source checker to pin the disabled BusyBox option and staging contract.
- The AliDDNS exact-SHA source/test/checker Actions and XY-C1 Build/TRX/artifact are required after commit; no physical-router L4 result is claimed.

---

## 2026-11-30 — Confirm SmartDNS absence with a complete procfs inventory

- Parent main SHA: `5b0a0c4adc0c5c223b424bacb301c55afb2f22fe`.
- Defect: SmartDNS treated `pidof smartdns` status 1 plus empty output as confirmed ABSENT whenever only `/proc/1/stat` was readable. That single-file check did not prove a complete process inventory and could permit duplicate daemon startup after a pidof false negative.
- Reuse the shared process lifecycle scanner on this path. A same-name process found despite pidof, malformed/inaccessible proc metadata, or an unavailable scanner yields UNKNOWN; only a complete no-match scan plus post-scan pidof check returns ABSENT. Exact executable/argv/start-time validation still gates PID signals.
- Add shell regressions for false-negative, full-absence and incomplete-stat cases; wire them into XY-C1 host validation. Exact-SHA SmartDNS/AI/XY Actions pending; no target-runtime L4 claim.

---

## 2026-11-30 — Parse p910nd idle timeout as a complete bounded integer

- Parent main SHA: 4cc61a9ad441281756ed8265375905e30d9efd7a.
- Defect: the -t option used sscanf(optarg, "%d", &timeoutparam). It accepted numeric prefixes such as 30junk or 3e2 as valid values and relied on an out-of-range %d conversion whose result is not safely representable as int.
- Add p910nd_parse_timeout_seconds() using strtol(), explicit ERANGE/INT_MAX checks, complete-token validation, and a positive-only contract. Keep conventional leading/trailing whitespace and an optional plus sign accepted; preserve the caller's output on failure.
- Add GNU89 regression cases for valid values, signs/whitespace, zero/negative/empty input, trailing garbage, decimal/scientific notation, INT_MAX overflow, very long overflow and null arguments. Pin the helper, CLI call site, test markers and Makefile dependency in the source checker/workflow; include the new policy header in push and PR path filters.
- The standalone policy compile/run passed locally under GNU89 with -Wall -Wextra -Werror -fsanitize=address,undefined. The full repo runner and exact-SHA Actions remain pending. Same-source XY-C1 Build/TRX/artifact must all pass before claiming L3; no printer hardware test is claimed.

---

## 2026-11-30 — Match RAETH PDMA RX two-byte offset to NET_IP_ALIGN

- Parent main SHA: `dda4d3ba47c02502074fb4fc44b72f3b3a420662`.
- Defect: `set_fe_pdma_glo_cfg()` enabled the hardware two-byte RX shift unconditionally although skb headroom depends on `NET_IP_ALIGN`. If it is not 2, hardware and software disagree about the received packet-data start.
- Add a testable policy that enables `RX_2B_OFFSET` only when `NET_IP_ALIGN == 2`. The GNU89/Werror ASan/UBSan fixture covers 0, 1, 2 and 3-byte alignments. RAETH workflow now runs it and checks the production register gate and path filters; XY-C1 already watches the changed PDMA source.
- Local GNU89/Werror/ASan/UBSan fixture PASS. Exact-SHA RAETH, AI handoff and XY-C1 Actions pending on THIS COMMIT. MIPS runtime and physical GE2 L4 remain unverified.

---

## 2026-11-30 — Align USB modem workflow contract with expanded metadata-read regression

- Parent main SHA: `3c304b2cdd7c0315f4deb8191ba6be2e05a519c8`.
- Exact USB modem run #46395076354 compiled and ran every GNU89/Werror/ASan/UBSan C fixture successfully, including the new bounded metadata-read tests for both the bulk read and trailing-byte probe.
- The final WDM/NDIS source-contract step failed at its existing test-output marker assertion: the fixture's success text was intentionally expanded to `USB modem node identity, bounded metadata reads and private staging: PASS`, but the workflow still expected the former shorter message. This was a stale checker expectation, not a C regression failure.
- Update that one expected marker. No production source changes in this checker-only slice; exact USB modem rerun is required.
- Exact AI handoff #46395076488 passed. XY-C1 #46395076399 was still in progress at last poll; no TRX/artifact result was yet confirmed on the same source SHA.

---

## 2026-11-30 — Bound USB modem metadata reads under repeated EINTR

- Parent main SHA: `eb7d164554d34a8edd00da1c18cd49c740d1fddb`.
- Defect: the root-managed USB modem node identity reader retried both its bulk metadata read and one-byte trailing-growth probe indefinitely on consecutive EINTR. A sustained signal storm could therefore keep a hotplug/QMI caller stuck instead of returning a bounded failure.
- Add `modem_node_file_read_with_retry()`, backed by the existing shared `rc_io_retry_policy.h`. One eight-retry counter is carried across both read sites and reset only after positive byte progress; the ninth consecutive EINTR is returned as EINTR. Existing no-follow, O_NONBLOCK, regular-file, owner/mode/link-count and parent-directory checks remain unchanged.
- Extend the GNU89 fixture with an injected read adapter. It tests eight retries then success, ninth-interruption failure on the main buffer read, and the same success/failure boundaries on the trailing-byte probe after a synthetic full-buffer read. The USB modem workflow source contract now pins both call sites and the retry semantics; the retry header is included in workflow path filters.
- Exact-SHA USB modem, AI handoff and same-source XY-C1 Build/TRX/artifact checks are pending at commit creation. No physical modem/router behavior is claimed.

---

## 2026-11-30 — Correct Networkmap AF_PACKET source-checker line-wrap contract

- Parent main SHA: `ae1d31406eb53ab3296afdbbed64900b326e2a13`.
- Exact Networkmap workflow #46393249509 on dd9b86b9 compiled and ran every GNU89/Werror/ASan/UBSan fixture successfully, including the new SO_ERROR errno tests. The final source checker failed only because it expected a multiline production call and argument to appear on the same line.
- Split that assertion into independent helper-call and argument checks. This checker-only correction is pending exact-SHA rerun; its C tests already passed on the previous SHA.
- Resume checkpoint ae1d3140 also identified the next source task: add bounded EINTR handling to USB modem metadata reads and the trailing-byte probe.

---

## 2026-11-30 — Live cross-session resume checkpoint

- Main baseline before the handoff checkpoint commit: `dd9b86b9145d33969f524ec70814c720764c9927`.
- Backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; it was only read, never changed.
- USB modem metadata reader helper present: `false`; corresponding EINTR regression present: `false`.
- Exact-head Actions on the baseline: NVRAM transaction boundary audit #46393249363 in_progress; XY-C1 Firmware Validation #46393249394 in_progress; Process lifecycle inventory - dd9b86b9145d33969f524ec70814c720764c9927 #46393249414 completed/success; MiniUPnP NFQUEUE SSDP packet framing regression #46393249532 completed/success; networkmap signal lifecycle stability regression #46393249509 completed/failure; MiniUPnP UDP datagram receive framing regression #46393249647 completed/success; 802.1x event-loop signal and descriptor safety #46393249400 completed/success; AI handoff documentation contract #46393249375 completed/success; MiniUPnP select descriptor bounds regression #46393249413 completed/success.
- Resume by polling the exact run IDs and following the first task in SESSION_HANDOFF. No L4 hardware claim.

---

## 2026-11-30 — Preserve AF_PACKET SO_ERROR through networkmap bind failures

- Parent main SHA: 132e3da6c9208cc4c5de97f0debefc0001cf29f6.
- Defect: after a successful getsockopt(SO_ERROR), iface_bind() returned failure when the output error was positive but did not assign that error to errno. create_socket() then captured an unrelated stale errno (or substituted EIO), obscuring the kernel's actual interface/socket failure. The no-link-address rejection similarly returned without setting errno.
- Route the returned SO_ERROR through a tested policy that validates the output length, maps a positive kernel error to errno, and maps malformed/negative results to EPROTO/EIO. Report non-ARPable interfaces as EAFNOSUPPORT.
- Add GNU89 regression coverage for success errno preservation, ENETDOWN/ENODEV propagation, malformed option lengths, negative values and absent link-layer addresses. Extend the production-source contract checker; existing Networkmap workflow already compiles this ARP policy test with ASan/UBSan.
- Exact-head Networkmap, AI handoff and same-source XY-C1 Build/TRX/artifact checks are pending at commit creation. No router hardware result is claimed.

---

## 2026-11-30 — Trigger LPRng workflow when the lock source checker changes

- Parent main SHA: c47997031a0b54d08a91b13c50cfc139445211c6.
- The previous exact LPRng run #46391213286 compiled and ran every C regression, including the new fallback-errno case, but failed in the source checker because it searched the helper body for its own function name. The checker-only fix is in c4799703. The LPRng workflow's path filter omitted `scripts/check_lpd_lock_policy.py`, so a checker-only correction would not trigger the regression workflow.
- Add the checker path to both push and pull-request path filters. The workflow already executes the checker after its GNU89/Werror/ASan/UBSan test fixture; this change ensures future checker-only edits cannot silently skip validation.
- Production source was unchanged from ff59d55a. XY-C1 run #46391213410 on that exact production SHA remains in progress at Build, with TRX and artifact upload pending. NVRAM audit #46391213296 is also pending execution. No L4 hardware claim.

---

## 2026-11-30 — Correct LPRng device-lock errno checker contract

- Parent main SHA: ff59d55a167f173b709320d2fff4cf84a2b22ad6.
- Exact LPRng run #46391213286 compiled and executed every C fixture through the new LockDevice errno case successfully, including ASan/UBSan. The static checker then failed on one tautological assertion that searched a function body for the function's own name; C function bodies do not contain their declarator.
- Replace that assertion with checks for the helper's actual body semantics: null output rejection/EINVAL, failure errno preservation with EIO normalization, success clearing the saved errno, and return-value preservation. No production source or C fixture changes.
- Exact-head retry is required for LPRng; XY-C1 #46391213410 is still building on production SHA ff59d55a, with TRX/artifact pending at last poll.

---

## 2026-11-30 — Preserve the actual LPRng device-lock fallback errno

- Parent main SHA: 8e9154eaff3ffdaf3f75dd2d08c61119d63f456e.
- Defect: LockDevice() saves the errno from the optional tty TIOCEXCL attempt, then falls back to Do_lock() but never refreshes the saved errno. When fallback lock fails, callers receive the stale ioctl error instead of the actual flock/lockf/fcntl failure (for example EWOULDBLOCK), obscuring lock contention and error handling.
- Add a result/errno policy used immediately after Do_lock(): failures preserve the fallback errno (normalizing a missing errno to EIO); success clears the saved error; a missing output pointer reports EINVAL. Tests cover stale TIOCEXCL-to-EWOULDBLOCK replacement, successful fallback, errno normalization and invalid output.
- Exact parent LPRng #46390724614 PASS (includes lock EINTR acquisition, LOCK_UN unlock and printer descriptor-zero regressions); AI handoff #46390724648 PASS; same-source XY-C1 #46390725009 is in progress. This new fallback-errno slice needs exact-head verification.

---

## 2026-11-30 — Accept printer descriptor zero as a valid LPR device handle

- Parent main SHA: `3d4927776d0b2038396479df46d74d44316572e1`.
- Defect: LPR request dispatch and printer-status reporting treated `fd_print == 0` as an unopened/failed printer. If standard input is closed, POSIX `open()` may legitimately return descriptor zero, causing valid print requests to be discarded and the printer to be shown offline.
- Initialize the global printer descriptor to the explicit `-1` unopened sentinel before daemon setup; centralize descriptor validity as `fd >= 0`; use that policy in both the REQ_RECV path and printer-status helper.
- Add GNU89 regression cases for negative sentinels, descriptor zero and ordinary positive descriptors. Wire the fixture into the existing LPRng ASan/UBSan workflow and extend its production-source contract.
- Exact-head LPRng, AI handoff and same-source XY-C1 Build/TRX/artifact checks are pending at commit creation. No hardware printer/runtime result is claimed.

---

## 2026-11-30 — Correct LPRng flock unlock operation

- Parent main SHA: `53a75190bec151a5cdb7f21d558ab80444c3f79a`.
- Defect: the `HAVE_FLOCK` branch of `Do_unlock()` passed `LOCK_EX | LOCK_UN`. Linux `flock(2)` documents `LOCK_UN` as the unlock operation; it is not combined with `LOCK_EX`. A host-kernel probe reproduced `flock(fd, LOCK_EX | LOCK_UN) = -1/EINVAL`, while plain `LOCK_UN` succeeds. Thus the flock backend could fail to release its advisory lock and retain the server/device lock until descriptor close.
- Change the operation to the documented `LOCK_UN` value. Extend the GNU89/Werror ASan/UBSan lock fixture with two independently opened descriptors: acquire exclusive lock on one, unlock it, then prove the observer descriptor can acquire and release the exclusive lock. The source checker pins the production `Do_unlock()` operation and regression invocation.
- Exact parent LPRng run #46389936035 PASS (all 19 steps, including the bounded lock-acquisition EINTR fixture and source checker). Parent AI handoff #46389936054 and process inventory #46389936209 PASS. XY-C1 #46389936085 is still building on parent SHA `53a75190`; this unlock correction requires a fresh exact-SHA build/TRX/artifact run. Physical printer L4 not verified.

---

## 2026-11-30 — Bound LPRng blocking printer-lock EINTR retries

- Parent main SHA: `dd2626a501ae12cb763d37d9e87692adebf25c4d`.
- Defect: LPRng `Do_lock()` called the selected `flock()`, `lockf()` or `fcntl(F_SETLKW)` backend once. A signal during a blocking printer/server lock wait was treated as a permanent lock failure, interrupting queue processing or daemon startup.
- Add a shared GNU89-compatible lock policy used by all three configured acquisition backends. It retries only EINTR, allows eight consecutive retries (the ninth interrupted syscall fails with EINTR preserved), propagates nonblocking contention and other errors immediately, maps an unset error to EIO and rejects invalid callback/fd inputs. Unlock paths are intentionally unchanged.
- Add a deterministic regression for all retry boundary semantics and a production source checker that pins the three backend adapters and Do_lock call sites. The LPRng workflow compiles the fixture with GNU89/Werror/ASan/UBSan and runs the new static checker.
- Predecessor exact evidence: networkmap PID-lock regression #46388827865 PASS and AI handoff #46388827887 PASS on `dd2626a`; p910nd lock retry #46387338225 PASS and process lifecycle #46387473639 PASS on their recorded exact SHAs. XY-C1 run #46388595347 remains IN_PROGRESS on production SHA `cd093b0`; Build is in progress, TRX and artifact upload pending. This LPRng lock slice is pending exact-head Actions; physical printer/USB L4 not verified.

---

## 2026-11-30 — Fix networkmap PID-lock test-token source in static checker

- Parent main SHA: `cd093b056e7a38de11c8428447b75484f2b071c8`.
- Exact networkmap run #46388595462 compiled and ran every GNU89/Werror ASan/UBSan fixture successfully, including the new PID-lock tests (`networkmap PID file atomic publish, symlink rejection and inode-owned cleanup: PASS)). The source checker itself passed the networkmap integration contracts, then failed only because a helper-symbol expectation was accidentally included in the PID test-source token tuple; Python concatenated it with the preceding adjacent string and looked for a non-existent combined string.
- Keep the helper contract checked against `pid_policy`/its function body, and keep test tokens limited to test source. No production code or fixture logic changes. Exact networkmap and XY-C1 runs on this checker-only SHA are pending.

---

## 2026-11-30 — Bound networkmap PID lifecycle flock interruptions

- Parent main SHA: `3a1463843a070eed3c1aeab19926a07b4999c324`.
- Defect: PID publication and inode-owned cleanup serialize through blocking `flock(LOCK_EX)`, but the lock helper returned immediately on EINTR. A signal arriving while another networkmap instance held the PID lifecycle lock could make startup or cleanup fail even though the lock was only temporarily unavailable.
- Add an injectable `flock` adapter and an eight-consecutive-EINTR retry ceiling for exclusive acquisition. The ninth consecutive interruption fails with EINTR preserved; EACCES and other non-EINTR errors remain immediate. The existing fail-closed temp cleanup and inode-identity rules remain unchanged; unlock/close still release kernel lock state.
- Add PID lifecycle regression cases for eight EINTRs followed by real lock acquisition, nine EINTRs bounded failure with no PID publication or staged-file leak, immediate EACCES propagation and invalid retry input. The existing `networkmap-signal-stability.yml` workflow compiles this fixture with GNU89/Werror/ASan/UBSan and runs the whole networkmap source contract.
- Exact predecessor evidence: networkmap signal/PID workflow #46386093282 PASS on `164e8749`; p910nd lock EINTR #46387338225 PASS and process lifecycle regression #46387473639 PASS on their respective exact SHAs; AI handoff validator #46387473545 PASS on `3a146384`. SmartDNS DNSMasq no-`mktemp` fix #1584b2cd has DNSMasq regression #46372996741 and same-source XY-C1 Build/TRX/artifact run #46372996892 PASS. New networkmap host/source and same-source XY-C1 Build/TRX/artifact checks are pending for this commit. No hardware L4 claim.

---

## 2026-11-30 — Correct compacted source contracts after timezone and p910nd refactors

- Parent main SHA: `bb092299c3e827076391b43dedddd0bbf9d0e21e`.
- Exact p910nd #46387045476 (source `5acca7aa`) passed the GNU89/Werror ASan/UBSan C fixture and failed the Python contract at its whitespace-bearing macro check. The first checker follow-up fixed the compacted macro spelling; p910nd #46387145059 (source `710f7df5`) passed the C fixture but exposed a raw-source declaration lookup that encoded a literal backslash-n. The current checker now uses regex across C whitespace; trigger exact verification on this commit.
- Exact process lifecycle regression #46387045472 (source `5acca7aa`) failed only at the updated timezone orchestration assertion: `timezone_update_compact` removes whitespace, but the checker still expected a space after the helper argument comma. Normalize that assertion to the compact representation. The earlier pre-fix failure #46386093698 was the stale old-call expectation and has already been superseded by the fix in parent `5ff7da9e`.
- No production source changes in this checker-only correction. Keep all test results attached to their exact source SHA.

---

## 2026-11-30 — Make p910nd lock-adapter source lookup whitespace-robust

- Parent main SHA: `710f7df5457d7450dd436ab0b51da42d6677d4d8`.
- Follow-up to checker correction: the C adapter declaration intentionally places `p910nd_lock_set_blocking()` on the line after `static int`; searching the raw source for a quoted newline escape remained brittle. Use the checker's existing regex support to locate the declaration across C whitespace, then inspect the adapter body.
- The previous exact p910nd run #46387045476 on `5acca7aa557987670b06f40116069715b27f0292` completed the GNU89/Werror ASan/UBSan C fixture successfully, but failed in the source checker at its whitespace-sensitive macro matcher. SHA `710f7df5457d7450dd436ab0b51da42d6677d4d8` has the compact macro assertion fix; its p910nd rerun was in progress at last poll. This commit fixes the remaining declaration lookup and triggers another exact-head p910nd workflow.

---

## 2026-11-30 — Correct p910nd source-checker whitespace matching

- Parent main SHA: `5acca7aa557987670b06f40116069715b27f0292`.
- Checker-only follow-up: `compact_c()` removes all whitespace, so the new lock-retry macro contract must compare the compacted token form; the source function-boundary lookup must retain the newline between `static int` and `p910nd_lock_set_blocking()`. Correct both matcher assumptions without changing production code or regression behavior.
- p910nd workflow #46387045476 and process-lifecycle regression #46387045472 were queued for the parent SHA at last poll; this checker-only repair triggers fresh exact-head checks. Parent timezone, DNSMasq and NVRAM results already recorded above remain bound to their own SHAs.

---

## 2026-11-30 — Bound p910nd blocking singleton-lock EINTR retries

- Parent main SHA: `5ff7da9e98a2c30c16aac90a98ccd61052cbde84`.
- Defect: `get_lock()` uses blocking `fcntl(F_SETLKW)` to wait for the active print server, but treated a single signal interruption as a hard startup failure. A normal unrelated signal while waiting could make the p910nd instance abort instead of continuing to wait for the singleton lock.
- Add an injectable lock-call adapter and an eight-consecutive-EINTR retry ceiling. The ninth interruption fails with EINTR preserved; non-EINTR errors remain immediate and the existing error path closes the descriptor, releasing any process-owned lock state. No lock is published before metadata validation and successful acquisition.
- Add GNU89/Werror fixture coverage for eight EINTRs followed by successful acquisition, nine EINTRs bounded failure, immediate EACCES propagation and invalid arguments; update the production source contract to pin the adapter and call order.
- Exact parent checks: RC timezone environment regression #46386093634 PASS on `164e874916735065a9f782455ce78727a7d8f490`; process lifecycle regression #46386093698 failed only because its static checker still expected the old unconditional kernel-timezone call. That checker was corrected in parent commit `5ff7da9e98a2c30c16aac90a98ccd61052cbde84`; its exact rerun and p910nd tests on this new source SHA are pending. XY-C1 #46386093551 was still at Build with TRX and upload pending on older SHA `164e874`; no L3 or hardware L4 claim.

---

## 2026-11-30 — Align process lifecycle integration contract with timezone fail-closed startup

- Parent main SHA: `164e874916735065a9f782455ce78727a7d8f490`.
- Exact process lifecycle regression #46386093698 failed only at `scripts/check_process_lifecycle_integration.py:1980`: its timezone startup assertion still required the pre-fix unconditional `setkernel_tz()` call and post-call status guard.
- Production `set_timezone()` now correctly routes the checked `setenv_tz()` result through `rc_timezone_kernel_update_after_env()`, so a failed NVRAM read/value application cannot publish a kernel offset derived from stale libc timezone state. The timezone-specific GNU89/Werror ASan/UBSan regression and its source checker passed on #46386093634; update the cross-module integration contract to require the new gate and regression marker.
- Exact DNSMasq lifecycle #46386093595 and NVRAM boundary #46386093668 also PASS on the same parent SHA. XY-C1 firmware run #46386093551 was still building at last poll (Build XY-C1 in progress; TRX and artifact upload pending). Re-run process lifecycle regression on this checker-only commit; then proceed with the independent p910nd blocking-lock EINTR fix.

---

## 2026-11-30 — Bound U2EC PID-file write EINTR retries

- Defect: `u2ec_publish_pidfile()` retried every `write()` interruption forever. A signal storm during daemon startup could keep U2EC from finishing PID-file publication and entering its event loop.
- Add an injectable writer and cap consecutive EINTR retries at eight; the ninth interrupted write fails with EINTR preserved. Any positive short write resets the consecutive-interruption budget. Existing close/error behavior remains, and the default wrapper still uses `write(2)`.
- Add GNU89 host regressions for nine consecutive EINTRs (bounded failure, exact call count, empty truncated file) and for eight EINTRs + one-byte progress + eight EINTRs (budget reset and complete PID contents). Extend the existing U2EC static source contract.
- Parent main `4e26e15e27e9afacc232d2903963227be97b81d6`: U2EC bounded socket-I/O workflow #46384713893 PASS, including both GNU89/Werror ASan/UBSan regression and production source checker; AI handoff #46384713976, 802.1x #46384713853, NFQUEUE #46384713943, MiniUPnP select #46384713841 and MiniUPnP UDP #46384713889 PASS. The older XY-C1 run #46384353707 belongs to SHA `15d653d11a198dbd4203f85ce43095afa265f3e6` and was still IN_PROGRESS at last poll; do not transfer it to main `4e26`.

---
## 2026-11-30 — Correct U2EC recv static-checker binding after implementation refactor

- Exact U2EC job #46384353857 on 15d653d11a198dbd4203f85ce43095afa265f3e6: GNU89/Werror ASan/UBSan compile and runtime regression PASS, including all newly injected EINTR-limit tests. Static checker FAIL was solely a stale assertion reading `errno = ECONNRESET;` from the thin `u2ec_recv_all()` wrapper after the implementation moved into `u2ec_recv_all_with()`.
- Move the full implementation-body lookup ahead of its assertions and bind the ECONNRESET/retry checks to it. This is a checker repair, not a production-code failure; rerun the exact U2EC workflow and AI handoff on the new source SHA.
- On parent SHA 15d653d11a198dbd4203f85ce43095afa265f3e6, AI handoff #46384353870 PASS; 802.1x #46384353648, NFQUEUE #46384353726 and MiniUPnP select #46384353677 PASS; process inventory #46384353697 completed successfully. XY-C1 #46384353707, MiniUPnP UDP #46384353834 and NVRAM audit #46384353817 were pending at last poll.

---

## 2026-11-30 — Bound U2EC FIFO, TCP receive and wait EINTR retry loops

- Defect: U2EC's scheduler FIFO read/write, untimed `select`/`pselect` wrappers and legacy complete-frame `recv` helper retried EINTR indefinitely. Repeated signal interruptions could keep FIFO event handling or remote-discovery wait paths spinning without returning control to the caller.
- Introduce one shared eight-consecutive-interruption budget for these untimed retry loops; a ninth consecutive EINTR returns failure with EINTR preserved. Positive receive progress resets the retry counter. Preserve the pselect signal-pending fast return and descriptor-set restoration between retries.
- Add deterministic syscall injection regressions for FIFO event delivery/read preservation, recv stream preservation, select/pselect retry exhaustion, while retaining existing one-EINTR retry and pending-alarm behavior. The existing U2EC GNU89/Werror ASan/UBSan stability workflow covers the changed policy, tests and source checker.
- Verified predecessor: Samba transaction journal fix `90f19afd80a7efe684630eff4ea0dcf4cfaa6544` passed Samba stability #46382244198, NVRAM audit #46382244171 and XY-C1 build/TRX/artifact workflow #46382244139. Corrected handoff contract passed AI docs #46382634072 on `31c0636f19dc04d3555c068855f2705629f60009`. These are predecessor results, not U2EC results.

---

## 2026-11-30 — Restore mandatory handoff checkpoint after exact-source validation

- Exact Samba share stability workflow #46382244198 on source SHA 90f19afd80a7efe684630eff4ea0dcf4cfaa6544 PASS, including the GNU89/Werror production-linked transaction fixture and durability/source checker.
- Exact AI handoff workflow #46382244082 on the same SHA FAILED because the handoff splice accidentally truncated the mandatory checkpoint section and left a partial old VPN task heading. Restore that complete contract from the valid parent handoff and preserve the newly updated Samba verification boundary and first action.
- MiniUPnP select #46382244107, UDP #46382244064, NFQUEUE #46382244053, 802.1x #46382244325 and Process inventory #46382244045 PASS. NVRAM audit #46382244171 and XY-C1 firmware validation #46382244139 remained in progress at the last poll.

---

## 2026-11-30 — Bound Samba configuration journal and transaction-lock EINTR retries

- Defect: the V1/V2 Samba crash-recovery journal used unbounded EINTR loops for read/write; V2 also retried the one-byte oversized-journal probe indefinitely, while samba_config_transaction_lock_acquire() retried blocking F_SETLKW without a retry ceiling. A sustained signal stream could pin account/passdb/config publication or recovery.
- Reuse the shared eight-consecutive-interruption policy for journal lock/read/write operations. Positive short reads/writes reset the retry budget; exhausted retries preserve EINTR, discard an unpublished state file and fail closed. Both journal generations' overflow probes are bounded and retain their actual read error.
- Extend the GNU89/Werror transaction regression with injected EINTR and short-progress sequences across V1/V2 writers/readers, bounded EOF probes and blocking lock acquisition. The existing Samba share stability workflow already covers these files.
- Parent main 0202b3e17a4b768983e4660aaaa51d13ef3adf4a: VPN-server lifecycle #46381675424 and AI handoff #46381675549 were in progress at last poll; 802.1x and MiniUPnP select regression steps had completed successfully but their runs had not finalized. No full XY-C1 or router-runtime claim for this Samba slice.

---

## 2026-11-30 — Fix PPP-only VPN regression compile command

- The first exact-head VPN workflow compiled and passed the OpenVPN injected EINTR regression, but the new PPP-only compile step failed before linking its source: its generated multiline shell command contained a doubled backslash, which the linker interpreted as an input filename (`cannot find \\`). This was a workflow quoting defect, not a C compile/test failure.
- Rewrite the PPP-only compile invocation as a single shell line to remove continuation escaping ambiguity. The PPP fixture remains GNU89/Werror/ASan/UBSan and still tests bounded acquire/release retries and lock release after close.
- Failed workflow: #46381480870 on commit `51f4e0c07aa76983ac1c70a4309ce2caf1a12530`; OpenVPN shared lease lock policy step passed; PPP-only step failed at linker command construction. Exact rerun pending after this correction.

---

## 2026-11-30 — Bound OpenVPN and PPP lease-lock EINTR retries

- Both compile-time branches of `vpn_server_lease_lock.h` used blocking `fcntl(F_SETLKW)` and unlock `fcntl(F_SETLK)` loops that retried every EINTR forever. A persistent signal storm could pin OpenVPN or PPP lease callbacks while acquiring/releasing the shared lease lock.
- Use the shared eight-consecutive-interruption policy for acquire and release in both APP_OPENVPN and PPP-only branches. Exhausted acquisition closes the descriptor and returns EINTR; exhausted release also closes the descriptor to drop the process-associated POSIX lock, then returns EINTR.
- Extend the OpenVPN lease regression with injected eight-then-success and ninth-interruption acquire/release paths, plus a child-process reacquisition check after failed unlock. Add a separate PPP-only build-mode regression to exercise the #else implementation. The VPN workflow compiles/runs both under GNU89/Werror/ASan/UBSan.
- Parent `324c94e9a428fa4699d4c7cdced2e3aa39f5c1bd`: HTTPD daemon lifecycle #46380579999 PASS; AI handoff #46380579601 PASS. NVRAM audit #46380579682 and HTTPD security #46380584301 were IN_PROGRESS at last poll.

---

## 2026-11-30 — Bound HTTPD lifecycle unlock EINTR retries

- httpd_lifecycle_lock_release() retried fcntl(F_SETLK, F_UNLCK) forever on EINTR. Under repeated signal delivery, HTTPD stop/restart cleanup could spin indefinitely.
- Reuse the shared rc_lifecycle_lock_retry_interrupted() policy (eight consecutive retries). After exhaustion, preserve EINTR and still close the descriptor so the process drops its POSIX record lock. The acquire path already has a separate wait_seconds bound and is unchanged.
- Extend the existing GNU89/Werror ASan/UBSan HTTPD interprocess fixture: eight unlock interruptions then success; ninth interruption returns EINTR and closes; a forked process verifies that close released the lock.
- Parent cd0e9d2c47ad8b6c88b75bf991204e09ccfc18dd: Firewall Startup Stability Regression #46380118635 PASS, including the lifecycle lock test; AI handoff validation #46380118680 PASS.

---

## 2026-11-30 — Bound firewall lifecycle lock EINTR retries

- `firewall_lifecycle_lock_acquire_path()` and `firewall_lifecycle_lock_release()` retried `fcntl(F_SETLK)` after every `EINTR` without a consecutive-retry bound. A sustained signal storm could hang firewall startup/rebuild or the cleanup path indefinitely.
- Add an eight-consecutive-EINTR budget to both lock and unlock operations. Acquisition fails through the existing descriptor-cleanup path with EINTR; release still closes its descriptor after exhausting retries, guaranteeing the process drops its POSIX record lock while reporting the unlock failure. Lock-contention waits remain separately bounded by `wait_seconds`.
- Extend the GNU89/Werror ASan/UBSan interprocess fixture with scripted fcntl interruptions: eight EINTR then success, ninth EINTR failure on acquire, equivalent release cases, and a child-process check that failed unlock still releases the lock after close. Inline workflow contract pins the bound and cases.
- Parent `0833f6ad89c7ed6baff4b9434acf13a9d9b72a73`: IAPP lifecycle/deadline regression #46379396584 PASS, optional XY-C1 MIPS IAPP compile PASS, AI handoff docs #46379396393 PASS. XY-C1 full firmware build #46379396709 was still at Build XY-C1; TRX/artifact pending.

---

## 2026-11-30 — Bound IAPP TCP frame overflow-read EINTR retries

- `IAPP_TCP_ReadFrame()` had an absolute five-second deadline for frame collection, but after filling its receive buffer it used an unbounded `do/while (read() == -1 && errno == EINTR)` to probe for one extra byte. Continuous signal delivery could therefore bypass the deadline and pin the IAPP event loop indefinitely.
- Bound consecutive interruptions at eight and re-enter `IAPP_TCP_Wait()` against the same absolute frame deadline before each retry. Non-EINTR failures and deadline expiry fail closed; trailing bytes remain rejected.
- Extend the existing GNU89/Werror ASan/UBSan deadline policy regression and source contract to test the retry budget, non-EINTR handling, NULL argument, and that overflow retries recheck the original deadline. Exact-head Actions pending; no local/target result claimed.
- Parent `f226882b42c999552da384c1d01f5704ece70ee4`: Networkmap signal/lifecycle regression #46378901179 PASS; AI handoff validation #46378900729 PASS. XY-C1 #46378900908 remains IN_PROGRESS before Build/TRX/artifact; no L3 claim.

---

## 2026-11-30 — Bound Networkmap PID-file writes under signal storms

- `networkmap_pid_file_publish()` retried every `write(EINTR)` forever while writing the staged PID record. A continuous signal storm could pin daemon startup/restart before the scanner initializes.
- Add an eight-consecutive-interruption budget through an injectable write wrapper. A successful partial write resets the budget; exhausting it fails with the original EINTR and removes the unpublished temporary file.
- Extend the GNU89/Werror ASan/UBSan lifecycle fixture with nine consecutive EINTR failures (bounded cleanup) and a two-EINTR / one-byte-progress / eight-EINTR / completion sequence (budget reset). Extend the existing Networkmap lifecycle source contract. Exact-head Actions pending; no local or target build claim.
- Parent `9fb75cf9aa46386f9f746d92e99a715289d54772`: WSDD2 netlink sender-authenticity regression #46378462142 PASS; AI handoff documentation #46378460026 PASS. XY-C1 #46378460056 was still in Build XY-C1; TRX and artifact steps pending.

---

## 2026-11-30 — Ignore userspace-spoofed WSDD2 route notifications

- The WSDD2 route-monitor socket consumes kernel-generated `NETLINK_ROUTE` address notifications, but `netlink_recv()` trusted every datagram without checking the sender's `sockaddr_nl.nl_pid`. A local userspace sender able to reach the multicast socket could trigger unnecessary WSDD2 service restarts with forged RTM_NEWADDR/RTM_DELADDR messages.
- Validate returned sender metadata and require the reserved kernel port ID 0 before parsing route attributes. Ignore valid userspace sender IDs; reject a short or non-AF_NETLINK source address as a protocol error.
- Add GNU89/Werror ASan/UBSan policy tests for kernel PID 0, nonzero userspace PID, short sockaddr and wrong family; extend the exact-source checker to pin sender validation before datagram parsing. Exact-head WSDD2 and XY-C1 results pending; no target-kernel runtime claim.
- Parent source SHA `8dbacf6076daedc262e9bc6d5bfbbeae7b5241fe`: UDPXY create/write/close regression #46377858123 PASS and AI handoff #46377858231 PASS. XY-C1 #46377858207 still pending Build/TRX/artifact at last poll.

---

## 2026-11-30 — Retry interrupted UDPXY HTTP request receives safely

- Defect: `read_command()` used one `recv()` on an accepted nonblocking TCP socket and treated every negative result as a terminal client error. With UDPXY's non-restarting signal handlers, an unrelated SIGCHLD/SIGTERM interruption could discard a valid request.
- Route request reads through a small wrapper using the existing eight-consecutive-`EINTR` policy. Positive data and EOF return unchanged; non-`EINTR` errors fail immediately; repeated signal interruption is bounded and preserves the final errno.
- Add deterministic injected-recv tests for interrupted-then-success, the nine-call retry limit, EAGAIN and EOF. GNU89/ASan/UBSan local regression passed; exact-head parser workflow will verify source and CI integration. Partial TCP request framing remains a separate follow-up because accepted sockets are nonblocking and must not stall the single-threaded event loop.

---

## 2026-11-30 — Return a negative error when UDPXY save_buffer cannot create its target

- `save_buffer()` returns an `ssize_t` byte count on success and `-1` for write/close failures, but its `creat()` failure branch returned positive `1`. Callers could interpret failed file creation as a successful one-byte write.
- Return `-1` on create failure and restore the captured errno after `perror("creat")`. Add injected EACCES coverage linked against production `util.c`; the fixture retains delayed close EIO, preservation of a prior write EACCES, and normal-success cases.
- Parent close/write regression #46376784604 PASS on source SHA `de942ad4c1e986f1ab1ec66d094596b33bc7a988`. The latest parent AI handoff contract #46377626610 PASS after the part-047 rolling-log rotation. Parent XY-C1 #46377008308 remains in progress at Build XY-C1, with TRX and artifact steps pending; this production-source change requires a fresh exact-SHA build.
- The new create-failure case and updated source checker are pending exact-head Actions. No local compile or MIPS/router runtime result is claimed.

---

## 2026-11-30 — Batch-rotate the development log after exact-head validation

- Exact-head AI handoff workflow `#46377008443` failed because `dev_log.md` had reached 120 dated records; the validator requires the oldest 100 complete entries to be archived before another root record is committed.
- Preserve the 100 oldest records verbatim, oldest first, in `docs/dev-log/2026/11/part-047.md`; retain the newest 20 prior entries in the root and record this rotation as the 21st root entry. The archive index records the UTF-8 byte count and Git blob SHA for lossless validation.
- The failed check was documentation-window governance only; UDPXY status-page, HTTP request-parser, MiniUPnP, 802.1x and process-inventory checks on the same SHA passed. XY-C1 was still running at the last poll.

---

## 2026-11-30 — Bound UDPXY HTTP send retries under signal storms

- The shared HTTP complete-send helper retried `EINTR` without a limit. A sustained signal storm could pin an HTTP worker indefinitely even after the status-page path was changed to use the helper.
- Permit eight consecutive interrupted sends, reset the budget after positive byte progress, and fail with the final `EINTR` when the budget is exhausted. This applies to status pages and short HTTP error/success responses.
- Extend the existing GNU89 ASan/UBSan test with nine injected interruptions and strengthen the status-page source contract. Exact Actions pending; no target runtime claim.

---

## 2026-11-30 — Remove stdio logging from UDPXY signal handlers

- Defect: `handle_quitsigs()` and `handle_sigchld()` called `TRACE(tmfprintf(...))` in asynchronous signal context. The logging path uses stdio/time formatting and is not async-signal-safe; a signal interrupting another logger call can deadlock or corrupt process state.
- Restrict both handlers to setting their existing `volatile sig_atomic_t` flags. Reaping and all diagnostics remain in normal event-loop context.
- Add a source-contract workflow that pins the flag assignments and forbids stdio, allocation, file and logging calls from either handler. Exact Actions pending; no target runtime claim.

---

## 2026-11-30 — Restore UDPXY errno after perror diagnostics

- Exact regression #46376595565 compiled the production utility and ran the injected close-error case, then failed its errno assertion: `perror("close")` changed the thread's `errno` before `save_buffer()` returned. The write-error diagnostic had the same preservation hazard.
- Restore the captured write/close errno immediately after each `perror()`, so callers receive the failure that determined the return value. Strengthen the source checker to pin both restoration points; the test already covers close EIO and write EACCES with a subsequent close EIO.
- Rerun the production-linked GNU89/Werror ASan/UBSan regression on the new exact SHA. Previous run failed at runtime; no PASS is carried forward.

---

## 2026-11-30 — Propagate UDPXY save_buffer close failures

- Defect: `save_buffer()` ignored the final `close()` result and returned the full byte count after a delayed writeback/storage error, reporting success even though file writeback failed.
- Check `close()` exactly once, report its error when all writes succeeded, and return failure. Preserve the original write errno when both write and close fail; do not retry ambiguous `close(EINTR)`.
- Add a GNU89/Werror ASan/UBSan regression linked against production `util.c` with injected write/close wrappers. It covers delayed close failure, primary write errno preservation and the success path. Exact-head Actions pending; no local build, MIPS firmware or router runtime result claimed.

---

## 2026-11-30 — Prevent UDPXY status-page heap disclosure and truncated HTTP replies

- Defects: `report_status()` cleared only `sizeof(bufsz)` bytes of its heap buffer, then sent `nlen` bytes even when `mk_status_page()` failed (which leaves the input capacity unchanged). A page-generation failure could therefore expose uninitialized heap contents. On success, the function used one `send()` and ignored short positive writes and `EINTR`, silently truncating the status page.
- Clear the full allocation, guard capacity arithmetic against overflow, reject failed/zero/over-capacity page results before sending any bytes, and use the existing complete-send policy used by other HTTP responses. Preserve socket mode restoration and propagate send errors.
- Extend the GNU89 HTTP-send policy regression with page-generation length gate boundaries and add an exact-source checker/workflow. Exact UDPXY/AI handoff/XY-C1 Actions pending; no router runtime claim.

---

## 2026-11-30 — Include errno definitions in UDPXY pid-file write fixture

- The rerun `#46375995443` progressed past the missing-link-symbol issue after test-only classifiers were added, then failed compilation because the fixture did not include `<errno.h>` for EAGAIN/EWOULDBLOCK/EPIPE/ECONNRESET. The test itself did not execute.
- Include the required system header and simplify the checker tokens to the function declarations actually present. Production code is unchanged in this test-only correction.
- A further exact-head workflow run is required before marking pid-file short-write completion verified.

---

## 2026-11-30 — Link UDPXY pid-file short-write test's utility error classifiers

- Exact workflow `#46375662449` on `16d03432341423d7ef1ddc52fa16b89e269bd243` failed before executing the test: `util.c:write_buf()` references the separately implemented `would_block()` and `no_fault()` predicates, which are not included in the focused translation-unit link.
- Add test-only implementations with the production error classifications (EAGAIN/EWOULDBLOCK and EPIPE/ECONNRESET) and pin their presence in the source checker. The actual `write_buf()` and `make_pidfile()` remain production code; the short-write fixture still drives the real filesystem through its syscall wrapper.
- Rerun the exact PID-file test after this correction; no pass is claimed for the earlier failed run.

---

## 2026-11-30 — Reject truncated UDPXY pid-file paths

- Defect: `set_pidfile()` returned success after `snprintf()` truncated a path to the caller's buffer, and then forcibly terminated the truncated path. A daemon could consequently lock/write a different unintended path instead of reporting insufficient capacity. A zero capacity could also underflow the final-byte write when assertions are disabled.
- Validate non-null arguments and nonzero capacity at runtime, then require the formatted length to fit completely before returning success. The destination remains safely terminated by `snprintf()`.
- Extend the pid-file policy regression and source checker to cover exact-fit, truncation, negative formatting results and zero capacity. Exact PID-file, AI handoff and XY-C1 Actions pending; no runtime result claimed.

---

## 2026-11-30 — Complete short writes when publishing UDPXY pid files

- Defect: `make_pidfile()` issued one `write()` for the PID string and treated any short positive write or EINTR as a fatal setup error, leaving a truncated pid-file after `ftruncate()`.
- Reuse the now-bounded `write_buf()` write-all path; it advances over short writes and caps consecutive EINTR. The caller still verifies that the entire PID string was written and reports failure otherwise.
- Add an integration regression that wraps the syscall to force a two-byte first write, then verifies `make_pidfile()` completes the remaining bytes and publishes the full PID. Exact PID-file, AI handoff and XY-C1 validations pending; no router runtime claim.

---

## 2026-11-30 — Close UDPXY pid-file descriptor zero on setup failure

- Defect: `make_pidfile()` closed its acquired lock descriptor on failure only when `fd > 0`. When the daemon starts with standard input already closed, `open()` can legitimately return descriptor 0; a later lock/truncate/write failure then leaves the pid-file descriptor and lock open while the caller handles the failure.
- Route the cleanup decision through a small policy that closes any acquired descriptor `fd >= 0` on error while retaining the descriptor on success to preserve the advisory lock.
- Add a GNU89/ASan/UBSan fd-zero boundary regression and a source checker tying the policy to `make_pidfile()`. Exact PID-file, AI handoff and XY-C1 Actions pending; no runtime result claimed.

---

## 2026-11-30 — Bound repeated EINTR retries in UDPXY utility I/O

- Four utility helpers (`save_buffer`, `txtf_read`, `write_buf` and `read_buf`) retried consecutive `EINTR` indefinitely. Repeated signals could pin these callers in a non-progress loop.
- Add a shared eight-consecutive-`EINTR` policy. Positive I/O progress resets the budget; unrelated errors reset it and fail immediately. Exhaustion returns the existing error form instead of spinning. Zero-byte writes now fail as `EIO` rather than repeatedly making no progress.
- Add a GNU89/ASan/UBSan policy regression plus a source contract pinning all four production call sites. Exact UDPXY utility, XY-C1 and handoff Actions pending; no local build or router runtime result claimed.

---

## 2026-11-30 UTC+8 — RAETH exact validation checkpoint b1f2111bee302d0a4ff22f5d334de630479c2443

- Production SHA: `b1f2111bee302d0a4ff22f5d334de630479c2443`.
- Main: `b1f2111bee302d0a4ff22f5d334de630479c2443`.
- RAETH: not found on first Actions page.
- AI handoff: in_progress (run #46374453109, b1f2111b).
- XY-C1: in_progress (run #46374452836, b1f2111b); firmware steps: Build XY-C1=pending; Verify TRX output=pending; Run actions/upload-artifact@cf430e030ddbb5b0abf93d22962f4752f3646cd9=pending.
- Failed selected jobs: none reported.
- LPRng XY-C1 #46371713291: `completed/success` on `fd44982ee8f3f95714a26be3f3b17f5eb1807e3c`.
- Backup ref: `72f4f157a084f8184b9597ca5bf334b8080e5807`.

---

## 2026-11-30 — Link UDPXY txtf_read regression against the real utility logger

- Exact UDPXY regression #46374307489 failed at link time before running the test: the focused fixture defined `tmfprintf()`, but `util.c` already provides the production implementation. This was a test-only duplicate-symbol error, not a production compiler or sanitizer finding.
- Remove the redundant fixture stub; retain the production `util.c` logger and the wrapped `read()` short-read sequence.
- Exact-head regression rerun required. The test remains unverified until the replacement run completes successfully.

---

## 2026-11-30 — Bound UDPXY text-file reads by remaining destination capacity

- Defect: `txtf_read()` reduced its remaining destination capacity after a short positive read but passed the original `maxlen - 1` to subsequent `read()` calls. A second short-read completion could therefore write past the caller's buffer.
- Fix the read request to use `left`, then add a deterministic short-read regression: the first read returns three bytes and the second must be limited to the four remaining bytes. The focused GNU89 ASan/UBSan link exercises the actual `util.c` implementation with only the read syscall wrapped; a source contract prevents recurrence.
- Exact UDPXY utility, AI handoff and XY-C1 validations are pending. No local compile, firmware build or target runtime result is claimed.

---

## 2026-11-30 UTC+8 — Record RAETH NAPI exact-SHA validation checkpoint

- Production source SHA: `da025189135b3b2682592dd20b5e693f414473fa`; main checkpoint: `da025189135b3b2682592dd20b5e693f414473fa`.
- RAETH workflow: not scheduled/not found.
- AI handoff workflow: completed/success (#46373579745, da025189).
- Production-source XY-C1: in_progress (#46373579772, da025189).
- LPRng production XY-C1 #46371713291: `completed/success` on `fd44982ee8f3f95714a26be3f3b17f5eb1807e3c`.
- No pending result is described as PASS. Backup branch remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

---

## 2026-11-30 — Bound UDPXY select/pselect interruption retries

- Both UDPXY server-loop variants retried every `EINTR` from `select()`/`pselect()` indefinitely. A sustained signal storm could starve timeout and request processing and keep the server loop alive without a bounded recovery path.
- Add one shared GNU89-compatible policy allowing eight consecutive interrupted waits, resetting the count after a nonnegative readiness result or a non-`EINTR` error. On exhaustion, both loops log the condition and fail closed with `ERR_INTERNAL`; descriptor validation and child-reaping order remain unchanged.
- Extend the existing ASan/UBSan policy binary and exact-source checker, and register the new production header in push/PR path filters. Exact UDPXY/umbrella/XY-C1 Actions pending; no target build or runtime result is claimed here.

---

## 2026-11-30 — Remove disabled BusyBox mktemp dependency from SmartDNS DNSMasq updates

- Defect: all three atomic DNSMasq publication/removal paths in `smartdns_dnsmasq_config.sh` invoked the external `mktemp` applet. This firmware intentionally disables BusyBox `mktemp`, so SmartDNS could fail while applying or restoring its resolver block even though its own config and INI staging already used the private mkdir allocator.
- Reuse `smartdns_temp_file_create()` / `smartdns_temp_file_cleanup()` for managed-block publication, managed-block removal and legacy exact-directive removal. The stage remains in a private 0700 sibling directory with a 0600 initial file; `cp -p` preserves the live DNSMasq mode, and final rename remains same-directory/atomic. Load the allocator before the dependent DNSMasq helper.
- Extend the real DNSMasq preservation test to replace `mktemp` with a failing shim and exercise all three operations, including user-directive preservation and staging cleanup. The source checker rejects any `mktemp` dependency in the helper. Exact DNSMasq workflow and any applicable XY-C1 checks are pending at commit creation; no local firmware or target result claimed.

---

## 2026-11-30 — Correct LPRng fallback-copy source checker

- Parent main: `fd44982ee8f3f95714a26be3f3b17f5eb1807e3c`.
- Exact LPRng workflow #46371713330 passed every GNU89/Werror/ASan/UBSan regression binary, including the new copy-stream suite, but the source checker expected two temporary-file allocations while the new ENOENT recovery branch correctly makes three.
- Correct the assertion to expect three allocations; retain explicit source-contract checks for the hard-link failure and ENOENT replacement branches.
- AI docs #46371713403 PASS. MiniUPnP select/UDP/NFQUEUE, 802.1x and Process inventory PASS. Exact LPRng rerun, NVRAM #46371713299 and XY-C1 #46371713291 pending; no firmware/L3 claim.

---

## 2026-11-30 — Repair LPRng hard-link fallback spool copies

- Parent main: `e9453aede79b7c3eee6801c3710ca2c3b85e232e`.
- `Make_temp_copy()` unlinked its temporary pathname before attempting a hard link. If linking failed, its fallback wrote to the now-unlinked inode and returned a nonexistent path; source read errors and zero-progress writes could also be mistaken for success.
- Recreate a named destination after failed hard-linking; copy through bounded-EINTR read and write-all helpers; fail closed and remove partial output on read/write/close errors.
- Regression injects short reads/writes, EINTR, source EIO after partial data, persistent EINTR and zero-progress writes. Checker pins the second named-temp allocation and production helper integration.
- LPRng host workflow and XY-C1 path filters cover this directory. Exact-head host/AI/XY-C1 validations pending; no local compile or firmware result claimed.
- p910nd checker correction `e9453ae`: p910nd #46370251590 and AI docs #46370251651 PASS; p910nd production XY-C1 #46370062102 Build/TRX/artifact PASS on `e6dd9cf`; NVRAM audit #46370062004 PASS.

---

## 2026-11-30 15:12 UTC+8 — Fix p910nd source-checker assertion ordering

- Parent main: e6dd9cf56e9afc2216f0ffd0a8f88773101a02fe.
- Exact p910nd #46370062000 completed the GNU89/Werror ASan/UBSan C regression successfully, then failed in Python with NameError because the newly added test-presence assertion referenced lock_tests before its assignment.
- Move the assertion directly after loading scripts/test_p910nd_sigpipe.c. Product C sources and runtime behavior unchanged. Exact p910nd rerun required; AI docs #46370062015 PASS on prior source.
- Firewall production XY-C1 #46368725984 and USB production XY-C1 #46368152659 both completed Build, TRX and artifact successfully on their respective exact product SHAs.

---

