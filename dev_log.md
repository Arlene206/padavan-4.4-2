## 2026-11-29 — Preserve self-pipe signals on overflow without unsafe handler logging

- Shared `udhcp/signalpipe.c` used a nonblocking pipe from its signal handler but called `bb_perror_msg()` when the one-byte write failed. That logger is not async-signal-safe; additionally, a full pipe could discard a new signal such as SIGTERM behind unrelated queued signals.
- Added per-signal `volatile sig_atomic_t` overflow flags. Signal handlers only issue the async-safe one-byte `write()` and set a flag on failure; no logging occurs in signal context. Normal-context `udhcp_sp_read()` blocks the registered signals while taking flags, returns pending SIGTERM first, then drains pipe bytes.
- Added isolated GNU89/Werror ASan/UBSan tests and source-contract checks for signal preservation, priority, coalescing, handler safety and mask serialization. XY-C1 source filter now includes shared `signalpipe.c`.
- Parent SHA `98a6e270db554b6506fb37610d83fd814a6f8c69`: WSDD2 netlink #46260777076, WSDD2 select #46260776973, Process #46260776971, MiniUPnP #46260776970 and AI docs #46260776968 PASS. NVRAM #46260776998 and XY-C1 #46260776966 were IN_PROGRESS at last inspection. Signalpipe Actions pending; no local/hardware result claimed.

---

## 2026-11-29 — Validate WSDD2 netlink message and attribute bounds

- `netlink_recv()` already rejected `MSG_TRUNC`, but its follow-on parsers still trusted nested lengths: `is_new_addr()` cast `NLMSG_DATA` directly to `ifaddrmsg`, and cast `IFA_CACHEINFO` data to a full structure without checking its payload length. `RTA_NEXT` also subtracts aligned attribute lengths from unsigned `size_t` without verifying padding fits, permitting underflow and out-of-bounds reads on malformed route datagrams.
- Replaced macro-based parsing with explicit, memcpy-based bounds checks for every netlink message and route attribute (including DELADDR). The parser rejects incomplete headers, short address payloads, truncated cacheinfo, invalid attribute lengths, partial alignment padding and trailing garbage; it permits a final message/attribute to omit all of its own trailing padding. Existing cacheinfo semantics (`cstamp == tstamp` means new) and MSG_TRUNC fail-closed behavior are preserved.
- Added GNU89/`-Wall -Wextra -Werror` ASan/UBSan cases for valid new/old notifications, missing/short payloads, malformed attributes, final unpadded tails, partial padding, DELADDR validation, concatenated messages and trailing garbage. Isolated host regression passed locally; full repository source contract and exact-head Actions are pending.
- Parent main `500378742b4c0cbb2bb28878e7150124d037cd6d`: DHCPv6 wait-timestamp checker #46260606435 PASS; MiniUPnP descriptor bounds #46260606436 and AI docs #46260606427 were IN_PROGRESS. The prior DHCPv6 run #46260489883 failed only on a brittle checker delimiter and was corrected by this parent. These exact-SHA results do not validate this source change.
- No MIPS runtime, exact-source firmware artifact or L4 router result is claimed.

---

## 2026-11-29 — Repair DHCPv6 wait-timestamp validation checker

- DHCPv6 timestamp production source at parent SHA `6a94be0e5958bca7417877ed62b5b4c448b2fc64` correctly has a zero initializer and updates the monotonic timestamp before each select. Exact-head workflow #46260489883 failed because the new source checker searched for a nonexistent tab-indented loop terminator; it did not reach a production assertion.
- Replaced loop substring extraction with stable global source-order checks anchored after the main event-loop marker. Requires initializer, pre-select monotonic assignment and only-then elapsed-time accounting; verifies XY-C1 watches `d6_dhcpc.c`.
- No local tests or hardware builds are claimed. The next exact-head workflow run is required to confirm the corrected contract.

---

## 2026-11-29 — Fix self-initialized DHCPv6 wait timestamp

- DHCPv6 `d6_dhcpc.c` declared a per-loop automatic variable as `unsigned timestamp_before_wait = timestamp_before_wait;`, reading its indeterminate value in its own initializer. DHCPv4's corresponding event loop initializes the same timestamp to zero for iterations where select is skipped.
- Replaced the undefined self-initialization with `= 0`; the timestamp is still overwritten by `monotonic_sec()` immediately before any actual select wait. Added a source checker covering initialization, timestamp assignment, select ordering and elapsed accounting.
- Added a dedicated DHCPv6 timestamp workflow and added `d6_dhcpc.c` to the XY-C1 push path filter so production changes trigger firmware validation.
- Parent SHA `e1714373b955cc720246321c1b9459f6eff6049f`: DHCP server select/self-pipe #46260246951 PASS; DHCPv6 message field #46260246903 PASS; lease deadline #46260246922 PASS; ARP probe #46260246929 PASS; AI handoff #46260246918 PASS; MiniUPnP #46260246978 PASS. Process/NVRAM/USB/XY-C1 remained IN_PROGRESS at last observation. New timestamp and same-SHA firmware Actions pending; no local/hardware result claimed.

---

## 2026-11-29 — Preserve DHCP self-pipe signal delivery across select EINTR

- The DHCPv4 server's select loop previously fell through to `udhcp_sp_read(&rfds)` after `select()` returned `EINTR`. POSIX leaves the fd_set contents unspecified after an error; the code could miss a queued SIGTERM/SIGUSR1 self-pipe descriptor and continue into packet receive.
- EINTR now takes a dedicated `continue` path before any fd_set inspection. The next iteration rebuilds the descriptor set and select observes the pending self-pipe byte.
- Added a GNU89 select-interruption policy test and an integration checker verifying the EINTR branch precedes `udhcp_sp_read()`; dedicated CI workflow compiles with ASan/UBSan. XY-C1 already watches the changed production `dhcpd.c` path.
- Parent exact-head DHCP field-policy #46260024976, lease deadline #46260024973, ARP-probe #46260025019, Process #46260024981, AI handoff #46260025025 and MiniUPnP #46260024991 all PASS on SHA `122f2a053a1013d1ef072e6e04c2e667d76c8f27`. NVRAM #46260025067, USB #46260025075 and XY-C1 #46260025031 remained IN_PROGRESS at last inspection. New exact-head select-policy and firmware checks pending; no local/hardware result claimed.

---

## 2026-11-29 — Reject zeroed DHCP client identities from lease lookup

- DHCPv4 packet ingress checked only that `hlen == 6`; unused dynamic lease slots are zeroed, and `find_lease_by_mac()` compared `chaddr` without first checking that the slot's `lease_nip` was allocated. A zero-`chaddr` DHCPREQUEST for `0.0.0.0` could be mistaken for a known lease and receive a protocol-invalid ACK.
- Added a six-byte/nonzero Ethernet `chaddr` predicate before table lookup and made MAC lookup ignore slots with `lease_nip == 0`. Ingress validation and the lease-table sentinel now independently fail closed.
- Added GNU89 policy tests for zero/invalid `chaddr`, empty slots and active lease identity matching. Extended the integration checker and the existing DHCP server policy workflow source filter to include `leases.c`; XY-C1 already watches this source.
- Parent exact-head DHCP lease atomic-write run #46259502776, NVRAM #46259502626, Process #46259502777, USB hotplug #46259502616, MiniUPnP #46259502663 and AI handoff #46259502609 all PASS on SHA `1cc7f3e9c30888deb2e814b8c57896665d82dea2`. XY-C1 #46259502648 remained IN_PROGRESS on that parent at last inspection. New DHCP source-specific and same-SHA firmware checks pending; no local or hardware result claimed.

---

## 2026-11-29 — Bound interrupted writes in DHCP lease-file persistence

- The shared atomic DHCP lease writer previously retried `write()` returning `EINTR` without a limit. A sustained signal storm could hold the DHCP daemon in lease persistence indefinitely.
- Added an eight-consecutive-`EINTR` retry ceiling, reset only after forward write progress; exhaustion returns the original `EINTR`, causing the atomic transaction to discard its staged file and preserve the prior lease database.
- Added fault injection for the ninth interrupted write and for two full retry windows separated by a partial successful write. The latter proves progress resets the retry budget. Updated the existing lease-file integration checker; workflow source filters already include the shared header and regression.
- LPRng exact-head integration #46259126746 PASS on parent SHA `be7ca299df8aa80c7bc3e96457bf3bd125eccf99`. XY-C1 #46259126735 and NVRAM #46259126784 were IN_PROGRESS on that parent at last inspection. New DHCP host/source-contract and same-SHA XY-C1 checks pending; no local or hardware result claimed.

---

## 2026-11-29 — Bound LPRng control-file writes against zero progress

- The active Broadcom build defines `-DTEST_WRITE`; `Receive_job()` routes control-file data through `Link_file_read()` into a local temporary file with `writetimeout == 0`. The legacy zero-timeout writer may loop indefinitely if `write()` returns zero for a non-empty request, and does not bound consecutive `EINTR` results.
- Added a dedicated local-spool writer: complete partial writes, retry at most eight consecutive `EINTR` results (reset after progress), fail with `EIO` on zero or impossible over-reported writes, and preserve other errors. Positive configured timeouts still use the existing timeout-aware helper; printer-data routing is unchanged.
- Parent LPRng regression #46258622296 on `447e76bcf4b958ec2af360c50ba125163df88cc2` passed after the concurrent parser-test and checker corrections. New local GNU89/`-Werror`/ASan/UBSan bounded-write harness passed; exact-head integrated LPRng Actions are pending.
- This slice makes no firmware-build or physical-printer claim.

---

## 2026-11-29 — Restore explicit end-of-session accuracy checkpoint contract

- AI handoff documentation check #46257567235 failed on exact SHA `4f74e34ce8867c42d56f5feaaf5a88eceff6714f`: the handoff had a `Mandatory handoff checkpoint` heading but omitted the canonical sentence `The checkpoint is mandatory; a document edit is conditional.` required by the validator.
- Added the exact contract plus the live-state, exact-head CI and first-next-action accuracy requirement, including the no-op/no-commit rule when the record is already accurate. This is a required governance correction, not a routine checkpoint-only commit.
- AI handoff run #46257668136 targets `546b54221ddf1defad2c7b9775908bda412b7dc6`, whose handoff predates this correction and is expected to fail the same assertion. The new push should trigger a fresh exact-head validation.

---

## 2026-11-29 — Correct LLMNR TCP checker truncation-type assertion

- Exact-head LLMNR TCP workflow #46257567356 on source SHA `4f74e34ce8867c42d56f5feaaf5a88eceff6714f` executed the GNU99 ASan/UBSan framing regression before the source contract failed at one checker assertion. Production correctly uses `ssize_t` for the `recvfrom(MSG_TRUNC)` wire length; the new checker mistakenly expected a `size_t` cast.
- Updated only the source-contract assertion to match the actual signed syscall return type and explicit buffer-bound comparison. No production code or regression behavior changed. Exact-head rerun is required for this checker correction.

---

## 2026-11-29 — Implement RFC 4795 unicast LLMNR over TCP

- `wsdd2` registers IPv4/IPv6 LLMNR TCP listening sockets, but `llmnr_recv()` previously called `recvfrom()` on the listening socket. It never accepted a client or consumed DNS/TCP length framing, so a unicast TCP query could not receive the required same-connection response; listener read errors could trigger service restart.
- Added accept handling, two-byte DNS/TCP framing, bounded allocation through the 16-bit maximum, an absolute five-second monotonic read deadline, fail-closed handling for short/invalid frames and EOF, and complete prefix/payload sends on the accepted connection. TCP listener and accepted response sockets set IPv4 TTL / IPv6 unicast hop limit to 1. UDP remains datagram-based and now drops datagrams reported as truncated by `MSG_TRUNC`.
- Added GNU99/Werror ASan/UBSan regression coverage for prefix boundaries, fragmented reads, incomplete frames, invalid lengths, slow-trickle deadline enforcement and a framed response round-trip, plus source-contract and XY-C1 path coverage.
- The standalone new TCP policy regression passed locally under GNU99/Werror/ASan/UBSan. The full repository source contract and exact-head Actions remain pending; no MIPS runtime or hardware result is claimed.

---

## 2026-11-29 — Publish networkmap PID files atomically and clean up only owned inodes

- The daemon previously wrote `/var/run/networkmap.pid` with `fopen("w")`, which follows a pre-created symlink and truncates its target. Its unconditional `remove()` could also delete a newer daemon's PID file during stale-process cleanup.
- Added same-directory `mkstemp` publication with complete-write handling and atomic rename; the stable `.lock` file uses `O_NOFOLLOW` and `flock`. The publisher records device/inode identity, and cleanup unlinks only a matching regular file while holding the same lock. Failed republish retains the prior identity.
- Added GNU89/Werror/ASan/UBSan tests for destination and lock symlinks, successor PID preservation, unrelated replacement files and identity retention. Source contracts and both workflow path filters now cover the new policy.
- Exact-head Networkmap signal workflow and XY-C1 Build/TRX/artifact verification pending; no router/hardware L4 result is claimed.

---

## 2026-11-29 — Make DHCP lease deadline creation and persistence fail closed

- `add_lease()` previously cleared a client's existing table entry before checking the wall clock, then stored `time(NULL) + leasetime` without validating the 32-bit absolute deadline. A failed clock read or epoch overflow could erase a valid renewal or wrap a new deadline into the past. DHCPDECLINE used the same unchecked addition; DHCPRELEASE used a raw timestamp.
- A checked deadline constructor now validates one captured clock snapshot before lease-table mutation and slot selection. Dynamic DHCPACK renewals are sent only after their record is stored; static mappings remain authoritative if optional tracking fails. DECLINE uses the maximum representable deadline when its clock is invalid, and RELEASE marks the lease expired with zero.
- `write_leases()` now refuses to overwrite the durable lease file when the clock cannot be represented, and serializes future deadlines as bounded signed relative durations rather than treating long positive durations as expired. This preserves the last valid file during clock failure and avoids silently dropping long-lived decline reservations.
- Added GNU89/Werror ASan/UBSan boundary tests and source-contract checks for deadline overflow, invalid clock handling, lease mutation order, ACK publication, durable file preservation and workflow triggers. Exact-head CI pending; no target-runtime or hardware result is claimed.

---

## 2026-11-29 — Deliver the LPR printer-status response completely

- The repaired `Job_status()` path still wrote its formatted TCP status response with one raw `write()` and treated any nonnegative result as success. A short stream write could therefore send only a prefix and silently truncate the status response.
- Reused the already-tested LPRng `lpd_send_all_with_retry()` policy with its per-call `MSG_NOSIGNAL` adapter. The existing GNU89 short-write/EINTR test already covers the send helper; the source checker now pins this status callsite to it.
- This change is independent of the bounded local status-file parser. Exact-head LPRng/XY-C1 results will be checked; no device/hardware behavior is claimed.

---

## 2026-11-29 — Complete UDPXY HTTP header sends across short writes

- The TCP control response in `udpxy.c::send_http_response()` called `send()` once and treated every nonnegative result as success. Stream sockets may return a positive short count, so a valid HTTP response could be truncated even though the server logged success.
- Added an injectable complete-send policy that advances only by bytes actually sent, retries EINTR, and fails closed on zero/oversized returns or other errors. The production adapter keeps the daemon's existing SIGPIPE policy. The response formatter now checks the full `snprintf()` result against the buffer capacity before sending.
- Added GNU89/Werror ASan/UBSan regression coverage for short writes, EINTR, zero writes, fatal errors, invalid arguments and complete byte-for-byte output, plus checker and workflow integration. Exact-head UDPXY run pending; this is a TCP response reliability fix, not a claimed remote memory-safety issue.

---

## 2026-11-29 — Bound local LPR printer-status parsing and descriptor handling

- The ASUS LPR `Job_status()` path read `/var/state/printstatus.txt` into a 512-byte line buffer and copied the quoted status into global `printerstatus[32]` using a length derived from unvalidated file contents. A long or malformed local status line could overflow the destination, omit its NUL terminator, or leave a stale value for the later `%s`. It also treated descriptor 0 as an open failure while failing to detect the actual `open() == -1` case.
- Added a bounded line parser that accepts complete quoted status values only when they fit including the terminator, handles LF/CRLF, rejects malformed/trailing data and leaves the destination untouched on errors. `Job_status()` now checks `open() < 0`, closes the printer and status-file descriptors, and fails with ACK_FAIL when the file is malformed, unreadable or has no status record.
- Added GNU89/Werror ASan/UBSan tests for the 31-byte boundary, overlong values, malformed quotes, line endings, non-status records and invalid arguments. The LPRng source checker and workflow now cover the production integration. Exact-head LPRng and XY-C1 results pending; this local-file robustness fix does not claim a remote exploit or hardware test.

---

## 2026-11-29 — Trigger XY-C1 firmware builds for the complete LPRng source tree

- The XY-C1 workflow watched only a short allow-list of LPRng files (user_auth, child, linelist, lpc/lpq and a few policy headers). It did not watch the active `lpd.c`, `lpd_dispatch.c`, `lpd_remove.c`, `lpd_lisa.c`, or the current LPD policy/test changes. Consequently source-level LPRng commits could receive host Actions but no matching firmware build.
- Added `trunk/user/LPRng/**` to the XY-C1 push path filter so all production LPRng, build and policy changes trigger the cross-build. This also schedules a fresh firmware validation for the current LPD source head when the workflow change lands.

---

## 2026-11-29 — Reject unauthenticated LPR cancellation from the busy parent path

- The LPR listener binds TCP port 515 on INADDR_ANY. While MFP_busy is set, main calls `processReq_LPR(clisockfd, 0)` in the parent process, where `lptstatus.pid` identifies the active print worker. `Dispatch_input()` previously routed `REQ_REMOVE` to the ASUS `Job_remove()` handler, which unconditionally sent SIGKILL to that PID; the standard LPR connect/control permission blocks are compiled out in this build. A remote LPR client could therefore cancel another client's active job.
- Added an explicit busy-parent remove gate: the busy parent now returns ACK_FAIL for REQ_REMOVE and does not call the legacy kill handler. The non-busy worker dispatch remains unchanged. This intentionally fails closed because the active ASUS path has no effective per-request management ACL.
- Extended the GNU89 ASan/UBSan policy test and source-contract checker to prove the busy-parent path is denied before Job_remove(). The exact-head LPRng and XY-C1 Actions will determine the integration result; no hardware result is claimed.

---

## 2026-11-29 — LPRng checker signature correction exact-head checkpoint (0679c71ed31f0e4216f95361872ef66b56b46d01)

## 2026-11-29 exact-head LPRng checkpoint (0679c71ed31f0e4216f95361872ef66b56b46d01)

- LPD busy-session compile/run step is now in the job's steps after checkout; the source checker was updated to the explicit processReq(int sockfd, int reject_busy) signature.
- Exact-head LPRng Actions: 46251413956 LPRng SIGCHLD reaper regression: in_progress/pending.
- HTTPD default-goal XY-C1 run #46250655318 on cd4584c62d6feabaeaf282293b4b9b339166d5e2: in_progress/pending; no result from this older SHA is transferable to newer source heads.
- The next action is to inspect any exact-head LPRng failure first, then check a fresh XY-C1 run on a source-triggering SHA for Build, TRX and artifact upload separately.

---

## 2026-11-29 — Remove unbounded LPR queue-name stack copies

- Trace: LPR request lines enter `Service_connection()` / `processReq_LPR()` in `lpd_dispatch.c` through a `char input[SMALLBUFFER]` buffer and are passed to `Receive_job()`, `Job_status()` and `Job_remove()`. Those handlers call `get_queue_name(input)`; the active `lpd.o` implementation copied the peer-controlled first token with `strcpy()` into `char QueueName_got[32]`, with no length check. The alternate `lpd_lisa.c` implementation had the same overflow.
- Added a shared in-place queue argument preparation policy that rejects NULL and trims the same space-delimited suffix without any fixed-size copy. The active build keeps its intentional historical queue-name bypass; the alternate implementation keeps its exact `LPRServer` comparison. This avoids changing queue acceptance while removing the stack overwrite.
- Added a 4095-byte token, in-place suffix trimming and NULL regression under GNU89/Werror ASan/UBSan, plus source-contract checks for both implementations and a workflow compile step. Exact-head LPRng and XY-C1 results are pending; no printer hardware result is claimed.

---

## 2026-11-29 — Update the remaining LPD checker signature after admission-mode split

- Exact LPRng run #46250888927 on `d0c5e3b542cb1bb122075decc290838840ad723e` compiled and passed the new busy-session GNU89 ASan/UBSan regression, then the source checker failed at line 266 because a second helper still extracted `processReq(int sockfd)` using the old signature. The earlier function-slice anchor had already been migrated; this remaining stale anchor was the first causal failure.
- Updated that final `handler_body()` signature to include the new `reject_busy` argument. No production code or test behavior changed. The exact-head LPRng workflow must rerun the complete policy suite and source-contract checks.
- XY-C1 validation for the product-source parent remains tracked separately; no firmware/TRX/artifact or hardware result is claimed here.

---

## 2026-11-29 — Place the LPD busy-request regression in the Actions job

- Exact LPRng workflow run #46250761201 on 0df725da1adc6a17da98d25368a32d0ec6cfa8c9 failed before creating a job. Inspection showed the new compile step was accidentally inserted under pull_request.paths rather than the job's steps, so GitHub did not load the workflow job. The product-source commit is not treated as CI-verified.
- Moved the GNU89 ASan/UBSan test invocation beneath the existing LPRng job steps and simplified the checker ordering assertion to compare the policy gate directly with the first printer open().
- The policy binary had already passed locally with GNU89, -Wall -Wextra -Werror, ASan and UBSan. Exact-head LPRng source/test and XY-C1 Build/TRX/artifact validation must rerun on the correction SHA.

---

## 2026-11-29 — Reject LPT-emulator OPEN requests while another printer owner is active

- The LPD accept loop intentionally routes a new LPT-emulator connection through `processReq()` when `MFP_busy` is already nonzero, so the protocol can return `ERR_SERVER_OCCUPIED`. That busy path called the same handler as a real worker, but `processReq()` checked only the process-local `busy` flag; main's intended `busy = TRUE` assignment is commented out. The flag therefore remained FALSE and a second connection could attempt to open/use the same printer while another worker or service owned it.
- Added an explicit `reject_busy` dispatch mode: busy accepts may read only an OPEN command and answer occupied; DATA/READ/CLOSE and non-command packets are rejected before printer I/O. Actual forked workers pass the non-busy mode and retain the existing OPEN behavior. The OPEN authorization also checks the explicit mode rather than relying on the stale global alone.
- Added GNU89/Werror ASan/UBSan policy cases for busy/non-busy dispatch and both command classes; wired the test and production source-order/call-site contract into the existing LPRng workflow. Exact-head LPRng and XY-C1 firmware Actions are pending; no printer hardware result is claimed.

---

## 2026-11-29 — Restore HTTPD executable as the package Makefile default goal

- Parent main SHA: db1129911a6c1ba617c4d426bdfd429490634384; atomic HTTPD build-system correction.
- Exact XY-C1 cross-build logs showed the HTTPD package stage compiled only httpd.o, then ROMFS failed because trunk/build/httpd/httpd did not exist. Root cause: the explicit dependency-only rule "httpd.o: httpd_select_fd_policy.h" appears before "all", so GNU make selects httpd.o as the default goal and never links the executable.
- Added an explicit ".DEFAULT_GOAL := all" at the top of the source Makefile. The all target already owns the full object list and link/strip commands, so package builds now produce the binary consumed by ROMFS.
- Extended scripts/check_httpd_select_fd.py to require the explicit default goal and executable link recipe. The focused HTTPD workflow watches both paths; XY-C1 already watches trunk/user/httpd/src/**. Exact-head HTTPD contract and XY-C1 Build/TRX/artifact verification pending.

---

## 2026-11-29 — Bound RAETH RX descriptor lengths to the DMA mapping

- Parent main SHA: d2dd50121df7d6bd7af264bfb0c61cb8a6fbe4f7; independent memory-safety fix across base PDMA, HW-LRO and RSS.
- All six RX functions used hardware-provided PLEN values in skb_put() without checking against the size of the buffer mapped for DMA. A corrupt/oversized descriptor could move skb->tail beyond the mapped payload; a short Ethernet frame could also reach eth_type_trans() without a complete Ethernet header.
- Added a shared length policy requiring packet_length >= ETH_HLEN and packet_length <= the exact DMA mapped length. The six paths validate before skb_put(); invalid frames are freed, counted as dropped on GE1 or the safely validated GE2 pseudo interface, and branch to the existing RX recycle label so the replacement DMA buffer is installed normally.
- Added GNU89/Werror ASan/UBSan tests for minimum Ethernet header, zero/short frames, exact buffer limit, one-byte overflow, undersized mapping and UINT_MAX; extended the six-function source contract, focused workflow and XY-C1 production-header trigger/unit test. Exact-head Actions pending; no MIPS DMA or physical packet-path result is claimed.

---

## 2026-11-29 — Extend GE2 fail-closed RX target guard to HW-LRO and RSS

- Parent main SHA: f3324b76dbf2a416d0c3546fe7bcee8e1e2f4075; follow-up atomic kernel-source completion.
- Review found that the same optional GE2 pseudo-netdev assumption existed beyond base PDMA in fe_hw_lro_recv() and all four RSS receive functions. Each had an unconditional netdev_priv(ei_local->pseudo_dev) prologue, logged and continued when a GE2 source-port frame had no pseudo interface (leaving skb->dev unset), and dereferenced p_ad again on the RX allocation/map failure path.
- Applied the shared target policy to HW-LRO and RSS rings 0–3. Each takes a local pseudo-netdev snapshot, drops/frees a GE2 skb before checksum/NAT/protocol-stack delivery when absent, increments primary RX drop stats, and jumps to the normal newly-mapped-buffer descriptor-recycle path. Error-label statistics now check pseudo_dev before deriving private data.
- Extended the source checker to inspect all six receive entry points (base PDMA, HW-LRO, RSS0–RSS3), added the HW-LRO/RSS C sources to the focused workflow and asserted all corresponding production paths remain in XY-C1 trigger coverage. Local policy sanitizer regression had passed on the parent; re-run exact-head sanitizer/source checks and XY-C1 firmware Build/TRX/artifact on this SHA. No MIPS or physical-router test is claimed.

---

## 2026-11-29 — Fail closed on PDMA GE2 packets without the optional pseudo interface

- Parent main SHA: d5eefef7b0b6cfc6e1897b0726ff8f542c6b217c; this is a separate atomic kernel-source fix.
- rt2880_eth_recv() unconditionally derived p_ad from netdev_priv(ei_local->pseudo_dev) even though probe intentionally continues when optional GE2 pseudo-netdev allocation/registration fails. For a GE2 source-port packet the old fallback only logged that the device was unavailable, then left rx_skb->dev unset, continued toward stack delivery, and dereferenced the invalid p_ad for statistics. The same unguarded stats pointer was used on RX allocation/map failures.
- Removed the unconditional private-data derivation. GE2 frames now require a registered pseudo-netdev snapshot before assigning skb->dev or entering netfilter/stack delivery; absent-target frames are freed, counted as primary-interface drops and the already-replaced RX buffer is rearmed normally. The skb_err path also increments primary-interface drops when GE2 is unavailable and only calls netdev_priv() after a pointer check.
- Added a GNU89/Werror ASan/UBSan policy regression for GE1/GE2/unknown ports with and without pseudo-device presence, a source contract for both success/error paths, and a dedicated workflow. XY-C1 now watches the production policy header; raether.c was already included. Exact-head host/source and firmware Build/TRX/artifact checks pending; no target DMA or physical GE2 test is claimed.

---

## 2026-11-29 — Reject HTTPD listener descriptors outside select() bounds

- Parent main SHA: c0f7ee7a06a9f9a05bf0cc38e7dbadae37cf5b97; this is a separate atomic source fix.
- The HTTPD accept loop uses select()/FD_SET() for both listener and accepted sockets. Accepted sockets were already rejected at FD_SETSIZE, but initialize_listen_socket() returned any nonnegative listener descriptor. If HTTPD inherited enough open descriptors before daemonization, a listener >= FD_SETSIZE reached FD_SET/FD_ISSET and invoked undefined fd_set access.
- Added a shared descriptor-range policy and reject the listener immediately after socket() and before fcntl/setsockopt/bind/listen. The guard closes the just-created fd while preserving EINVAL. GNU89/Werror ASan/UBSan regression covers -1, 0, FD_SETSIZE-1, FD_SETSIZE and INT_MAX; object dependency and focused source-contract workflow are included.
- Expanded XY-C1 firmware path coverage to all trunk/user/httpd/src/** sources so future HTTPD source/header/Makefile changes cannot silently miss the product build. Local sanitizer policy test PASS; exact-head HTTPD source-contract and XY-C1 Build/TRX/artifact checks pending. No target or hardware result is claimed.

---

## 2026-11-29 — Guard ASUS infosvr select descriptors

- Parent main SHA: ba68db0435111093fba1d6dd61a21f22ec23af09; the resulting SHA is this atomic change.
- open_socket4() previously accepted every nonnegative socket descriptor, and main() passed it directly to FD_SET / FD_ISSET. A process descriptor at or above FD_SETSIZE makes those macros access outside the fd_set object.
- Added a self-contained select-fd policy; reject an unrepresentable socket immediately after socket(), close it while preserving the original errno, and recheck the invariant at the event-loop boundary before any fd_set access. Added a GNU89/Werror ASan/UBSan regression for -1, 0, FD_SETSIZE-1, FD_SETSIZE and INT_MAX, plus source-order/cleanup contracts and an object-header dependency.
- Added the infosvr regression to its focused host workflow and explicitly added trunk/user/infosvr/** to XY-C1 trigger coverage with a detector unit test. Local GNU89 ASan/UBSan boundary regression PASS. Exact-head host/source, AI handoff and XY-C1 Build/TRX/artifact Actions pending; no hardware discovery result is claimed.

---

## 2026-11-29 — Roll back LPD printer state when worker fork fails

- Parent main SHA: `69096ce4f81619fc522a5e5eb41734717d109494`; the resulting SHA is this atomic change and should be resolved from live `main` at the next takeover.
- New failure found in `trunk/user/LPRng/src/src/common/lpd.c`: the `fork() < 0` branch was empty. Execution fell through into parent publication and set `lptstatus.pid = -1` / `lptstatus.busy = TRUE` after the pre-fork reservation set `MFP_busy=1`. No worker exists to emit SIGCHLD, so the printer can remain permanently busy.
- Add a GNU89 fork-result policy that invokes rollback on failure, preserves the original fork errno across cleanup, and falls back to EAGAIN if fork failure leaves errno unset. Production rollback clears lptstatus/global/NVRAM busy state under the printer lock, clears the busy IP and closes/resets the accepted client socket before accepting another job.
- Add regression coverage for parent PID, child zero, failure with explicit EAGAIN, failure with unset errno, callback errno clobber, and missing rollback callback. Wire a GNU89 ASan/UBSan test and source contract into the LPRng workflow. Exact-head Actions pending; no hardware printer test is claimed.

---

## 2026-11-29 — Guard IGMPproxy pselect descriptor and raw-socket startup

- Main parent SHA: `182b9c5fa8fa34d4ad07b56fc0228866bfd57cb1`; resulting SHA is THIS COMMIT (resolve from Git history on next takeover).
- Package inspection confirmed upstream IGMPproxy 0.3 SHA256 `d1fc244cb2fbbf99f720bda3e841fe59ece9b6919073790b4b892739b1b844eb`; package rules copy local `src/` and apply `patches/*.patch`.
- Upstream `igmpproxy.c` inserted global `MRouterFD` into `fd_set` via `FD_SET` / `FD_ISSET` without validating `FD_SETSIZE`. `enableMRouter()` logged failed `socket()` but continued to `setsockopt(-1, MRT_INIT)`; `igmpProxyInit()` ignored MRT_INIT failure and continued, allowing `FD_SET(-1)`. High descriptors were also unsafe; failed MRT_INIT leaked the socket.
- Added shared fd policy, production patch to pinned upstream 0.3, GNU89 ASan/UBSan boundary regression, source checker, checksum/patch-application workflow and XY-C1 package trigger/detector coverage. The patch validates before MRT_INIT and pselect, closes/resets on failure, blocks VIF/event-loop startup after MRT_INIT failure, makes shutdown safe for an unowned fd, and propagates config/init/fork/run failure to process status.
- Exact-head patch/application, sanitizer/source-contract, and XY-C1 Build/TRX/artifact Actions for THIS COMMIT pending; no firmware artifact or physical multicast/IPTV test is claimed.

---

## 2026-11-29 — Make both UDPXY statistics-pipe ends non-blocking

- The context initializer only set `O_NONBLOCK` on the statistics pipe's read end. The existing worker-side `tpstat_update()` explicitly tolerates `EAGAIN` when the pipe is full, but the write descriptor was blocking, so a busy router could instead stall a forked request worker while it writes a statistics record.
- Set both pipe descriptors non-blocking and route either fcntl failure through the just-added context cleanup path. Extend the production-linked sanitizer test to verify both flags and fill the pipe with atomic `PIPE_BUF` writes until `EAGAIN`, proving the writer doesn't block. Add the initializer and test paths to both workflow path filters.
- Exact-head UDPXY host regression and XY-C1 build are required; no hardware IPTV result is claimed.

---

## 2026-11-29 — Repair UDPXY checker anchors and restore mandatory handoff checkpoint

- Exact-head UDPXY run #46245521269 on `719b8b183b5106d0dcaef0520d31dbbfa1871b5e` passed both GNU89 ASan/UBSan binaries (FD_SETSIZE policy and production-linked server-context cleanup) but its source checker failed because the newly added Python search string contained a doubled backslash and therefore did not match the C function's newline-separated declaration.
- Exact-head AI handoff run #46245521240 failed because the active handoff lacked the validator-required mandatory end-of-session accuracy checkpoint, `## Active task` heading, and cross-session execution mandate. Restore the explicit checkpoint and atomic-main-commit rule; no product source change in this follow-up.
- Re-run the complete UDPXY and AI checks on the new exact SHA. XY-C1 #46245521239 was IN_PROGRESS at `Build XY-C1`; NVRAM #46245521225 was auditing raw ioctl/kernel callers; Process inventory #46245521189 and MiniUPnP #46245521198 had PASSed on `719b8b1`.

---

## 2026-11-29 — Fail closed on UDPXY server-context initialization errors

- `init_server_ctx()` returned errors on client-table allocation, `pipe()` and nonblocking `fcntl()` failures, but both select-loop callers ignored the return and continued toward `FD_SET`/accept using incomplete state. Partial failures leaked the client table or pipe descriptors. The old zero-initialized pipe descriptors also meant cleanup could close standard input when initialization failed before `pipe()`.
- Initialize owned descriptors to `-1`, detect client-table allocation-size overflow, route allocation/pipe/fcntl failures through one cleanup path, preserve the triggering errno, and make `free_server_ctx()` idempotent by relinquishing descriptors before close and restoring sentinels. Both select and pselect callers now check initialization status and clean up when listener setup fails; the select variant also frees its accept-array allocation when multicast-address parsing fails.
- Add a GNU89 ASan/UBSan regression linked to production `ctx.c`: successful init/free twice, deterministic size overflow, and deterministic `pipe()` failure under a child-process `RLIMIT_NOFILE=3`. Source assertions pin both caller gates and cleanup. Exact-head UDPXY and XY-C1 checks required; no hardware IPTV validation is claimed.

---

## 2026-11-29 — Correct UDPXY out-of-range diagnostic newline

- Beijing time: 2026-11-29 17:05 (UTC+8). Parent main SHA: `a246f1314765d9672092534e9789836070dce4ba`; resulting SHA is THIS COMMIT and must be resolved from Git history.
- Exact-head UDPXY regression #46245208715 PASS on `a246f1314765d9672092534e9789836070dce4ba`; its GNU89 ASan/UBSan boundary binary and normalized source contract both passed. Exact-head AI handoff #46245208693 and MiniUPnP select-fd #46245208697 also PASS on that SHA.
- Review of both UDPXY server variants found the new out-of-range-client diagnostic contained two backslashes before `n`, so it printed the literal characters `\\n` instead of ending the line. Correct both `sloop_p.c` and `sloop_s.c`; extend the existing source contract to require the single C newline escape and reject the doubled form.
- The older XY-C1 Firmware Validation #46244934009 remains IN_PROGRESS on ancestor SHA `a6c1630ad2f5c0881021ed14fd64b794249f2858`; it is not validation of current main. This production-source commit should trigger a fresh XY-C1 run through the existing `trunk/user/udpxy/**` filter. Exact-head Actions for THIS COMMIT are pending; no local firmware or hardware result is claimed.

---

## 2026-11-29 — Normalize UDPXY descriptor-prune checker whitespace

- The corrected UDPXY select-order checker advanced further on exact SHA `9b07ffaf7b0d08ba6b2801104fe970ff18daa6a5`, but failed on its literal close-call assertion: production uses `(void)close(asock[i].fd)`, while the checker expected a space between `close` and `(`. The GNU89 ASan/UBSan boundary test passed.
- Normalize whitespace in the bounded client-prune block before checking the close and stable-order compaction statements. This is a checker-only repair; no product source change.
- Re-run the exact-head UDPXY select workflow. XY-C1 Build XY-C1 remains separately in progress on ancestor source SHA `a6c1630ad2f5c0881021ed14fd64b794249f2858`; NVRAM boundary audit on that SHA completed PASS.

---

## 2026-11-29 — Correct UDPXY select checker ordering

- The new UDPXY descriptor boundary regression itself passed on exact SHA `a6c1630ad2f5c0881021ed14fd64b794249f2858`. Its source-contract step failed because the checker incorrectly expected the accepted-client prefilter to occur after the listener's `FD_SET`; production code correctly prunes clients before constructing the entire set.
- Correct the source checker to assert the actual safety order: validate listener/pipe, prune accepted clients, then set base and client descriptors. No product source change in this follow-up.
- Re-run UDPXY select and exact-head XY-C1 checks for the correction SHA.

---

## 2026-11-29 — Guard UDPXY select/pselect descriptor bounds

- UDPXY's server loops inserted the listener, statistics pipe and every accepted HTTP socket into `fd_set` without checking `FD_SETSIZE`. A high descriptor can make `FD_SET` / the downstream `FD_ISSET` in `process_requests()` access beyond the bitset and invoke undefined behavior.
- Both the `select()` and `pselect()` implementations now fail closed if the listener/statistics read-end is not representable, and close/compact an out-of-range accepted client before constructing the fd set. Valid clients remain in their original order; no out-of-range descriptor reaches the request processor.
- Added a GNU89 ASan/UBSan boundary test for -1, 0, FD_SETSIZE-1, FD_SETSIZE and INT_MAX, plus source-order checks over both production loops. Exact-head host and XY-C1 build verification are required; no hardware IPTV validation is claimed.

---

## 2026-11-29 — Reject truncated Networkmap discovery replies

- The ASUS iBox and NBNS discovery parsers also used fixed-size UDP buffers with `recvfrom(..., 0, ...)`. Peer-IP/port binding and NBNS record-count checks protected fields within the copied prefix, but did not prove the complete wire datagram fit the buffer.
- Request the original datagram size with Linux `MSG_TRUNC` and require it to fit before parsing either response. Add boundary tests (including maximum UDP length) and exact source contracts for both receive paths.
- Exact-head Networkmap GNU89/ASan/UBSan/source Actions and XY-C1 firmware verification are required. This rejects incomplete oversized datagrams; peer matching still does not authenticate content against a malicious host at the queried IP.

---

## 2026-11-29 — Correct Networkmap source-checker assertion style

- The just-created Networkmap checker additions initially used a `require()` helper that this script does not define; its existing contract style is plain Python `assert`. Convert the three new receive-size checks to direct assertions without weakening the contract.
- The source change remains the `MSG_TRUNC` receive-size guard; this follow-up only prevents a checker NameError. Validate the new exact SHA with the Networkmap host/sanitizer workflow and XY-C1 build.

---

## 2026-11-29 — Reject truncated Networkmap ARP datagrams

- Networkmap receives untrusted LAN ARP packets into a fixed 64-byte buffer using `recvfrom(..., 0, ...)`. Packet-socket receive without `MSG_TRUNC` reports only the copied prefix; a longer malformed datagram could therefore be parsed as if its truncated ARP header were a complete frame.
- Request the original datagram length with Linux `MSG_TRUNC`, then reject any length above the receive buffer before inspecting the ARP header. Keep the existing short-frame drain behavior, and add an isolated GNU89 ARP size policy regression plus a source-order contract.
- Exact-head Networkmap sanitizer/source Actions and XY-C1 firmware verification are required. The change only rejects oversized/truncated ARP datagrams; it does not authenticate ARP ownership or prevent normal LAN ARP spoofing.

---

## 2026-11-29 — Guard MiniUPnP select descriptors against fd_set overflow

- MiniUPnP previously passed listener, accepted HTTP client, control, event-notify and queued-send descriptors directly to unchecked `FD_SET`; it also used unchecked `FD_ISSET`. Any descriptor at or above `FD_SETSIZE` makes these macros access outside the bitset, causing undefined behavior and possible memory corruption if enough sockets or unrelated descriptors are open.
- Added a shared select-fd policy and routed the daemon, event notification and delayed UDP-send paths through it. An out-of-range essential descriptor triggers orderly shutdown; an oversized HTTP client is retired individually; invalid event sockets and queued sends are marked/dropped before fd_set macros are called.
- Added GNU89 ASan/UBSan boundary tests for -1, 0, FD_SETSIZE-1, FD_SETSIZE and INT_MAX, invalid arguments and max-fd invariance, plus source checks prohibiting raw FD_SET/FD_ISSET in all three production owners. Both Linux and nftables Makefile dependencies are updated. Exact-head host Actions and XY-C1 build remain integration gates; no hardware result is claimed.

---

## 2026-11-29 — Make the IAPP event-log policy header self-contained

- Exact-head IAPP lifecycle run #46243626813 on `d7898348ae69bab55ef20a5180a7cc4f4fa4fe2b` failed while compiling the existing interface/receive-length regression: the newly extended policy header used `errno`, `EINVAL`, `EOVERFLOW`, `EINTR` and `EIO` without including `<errno.h>`. The optional XY-C1 MIPS event-log target compile job in the same run passed.
- Add the header's direct `<errno.h>` and `<sys/types.h>` dependencies, and pin both in the source contract so the policy is independently includable. This repairs the reported compile failure; all downstream steps of that failed job were skipped.
- Exact-head IAPP host regression and target compile are required again; no physical AP validation is claimed.

---

## 2026-11-29 — Roll back partial Ralink IAPP event-log appends

- The optional IAPP event logger wrote each event with buffered `fwrite()`. A short/disk-full write could leave a partial binary record in the file, while subsequent one-second snapshots appended after the corrupt tail. The append-size preflight bounded total bytes but did not keep a failed batch atomic.
- Replace stdio appends with direct descriptor writes, retry EINTR/short writes, and truncate back to the original length on any write failure. Report rollback failure without masking the original errno. Open the fixed log leaf with `O_NOFOLLOW|O_NONBLOCK`, verify it is a regular file, and apply the same leaf/type checks to startup/shutdown cleanup.
- Extend the existing GNU89 ASan/UBSan policy regression with partial-record, EINTR, short-write, rollback-failure, zero-write and overflow cases; the existing IAPP workflow also compiles the optional source with the XY-C1 MIPS toolchain. Exact-head host/target Actions are required; no physical AP validation is claimed.

---

## 2026-11-29 — Replace time-seeded MD5 challenges with kernel randomness

- `md5_receive()` reseeded libc `rand()` from `time(NULL)` for every authentication request. Connections handled in the same one-second bucket therefore reused the same challenge, making captured response replay possible within that window; the challenge was also predictable from the clock.
- Replace the time-seeded PRNG with an exact-length read from `/dev/urandom`, fail closed if the kernel source cannot be opened/read/closed, and bound consecutive EINTR retries. No weak fallback is allowed.
- Add a GNU89 ASan/UBSan callback suite for partial reads, EINTR limits, EOF, read/open/close failures, invalid lengths and errno preservation; extend the source contract to forbid the old `srand()/rand()` challenge path. Exact-head auth regression and XY-C1 build remain integration gates.

---

## 2026-11-29 — Pin atomic main commit wording in handoff

- Exact-head AI handoff workflow #46242812605 on `0141f6797d226624e21a5c59ca9458abe1a110f9` failed because the cross-session mandate described the complete tree/commit workflow but omitted the validator's required phrase `one atomic main commit`.
- Added the exact requirement to the handoff and recorded the failed run for transparent follow-up. This is a blocking handoff-contract defect revealed by the just-completed validator; product source unchanged in THIS COMMIT.
- Re-run the AI handoff contract on this commit's exact SHA. No target firmware or hardware result is implied.

---

## 2026-11-29 — Close the MD5 response spool on every exit

- The previous MD5 receive fix checked the upload/digest close and terminal ACKs, but a further pass found `md5_receive()` returned success with its final response `tempfd` still open. Read/ACK failures after opening that descriptor also returned through the error label without releasing it, leaking one descriptor per request.
- Check the response descriptor close before reporting success and close any still-owned descriptor on all error exits while preserving the original errno. Extend the workflow source contract to require success-path closure and error-path cleanup; the close-policy sanitizer tests cover the one-owner behavior.

---

## 2026-11-29 — Check MD5 spool closes and response ACK writes

- `md5_receive()` still ignored close errors after receiving the authenticated payload and after hashing the spool, so delayed writeback errors could be mistaken for a complete file. It also ignored both terminal ACK writes; for an empty response this could return success without delivering any ACK.
- Reuse the tested single-owner authentication close policy for the input spool and digest descriptor, and use the checked LPRng `Write_fd_len()` path for both failure and success ACKs. Any close/ACK error now takes the fail path with a specific diagnostic.
- Extend the source contract to require the two checked close calls before digest completion and checked ACK writes; the GNU89 ASan/UBSan close-policy regression introduced in the preceding commit exercises errno/ownership fault paths. Exact-head auth and XY-C1 Actions remain the integration gates.

---

## 2026-11-29 — Fail PGP receive on spool close errors

- `Pgp_receive()` previously ignored the close result after writing the incoming encrypted stream, then immediately decoded the spool. A delayed filesystem writeback/close error could therefore allow an incomplete authentication payload to be treated as complete. It also ignored the close result for the encoded response descriptor.
- Added a single-owner close policy: transfer descriptor ownership to close exactly once, invalidate the stored descriptor even on error (do not retry an EINTR close that may already have released it), preserve close errno, and use EIO if a failing callback leaves errno unset. Both PGP receive spool closes now fail the operation with an explicit diagnostic rather than continuing.
- Added GNU89 ASan/UBSan fault-injection tests for success, close failure, errno fallback and invalid arguments, and extended the exact-source workflow contract to require both checked close sites before/after the correct stages. No firmware/hardware result is claimed.

---

## 2026-11-29 — Declare ioctl before the early LPD printer adapter

- The XY-C1 cross-build at exact SHA `835fbe92e3bf17405a563423ddda91b4c13b05ff` exposed an LPRng C declaration-order error: `lpd_system_printer_status()` called `ioctl()` before the later `<sys/ioctl.h>` include, producing an implicit declaration followed by a conflicting variadic prototype under the target musl compiler.
- Move the single ioctl header include into the initial system-header block, before the adapter, and pin that ordering in the LPRng source checker. The exact current SHA `61f8aa95b74615b9acda1745609245070065a762` XY-C1 build was still running when this fix was staged; its result remains tied to that old SHA, and the follow-up build must verify the correction.

---

## 2026-11-29 — Prevent p910nd print-byte counter signed overflow

- `Buffer_t.totalin` and `totalout` were signed 32-bit `int` counters incremented for every accepted/written byte. A raw print job larger than `INT_MAX` could overflow them, invoking undefined behavior even though they are used only for completion diagnostics.
- Convert both fields to an unsigned 64-bit counter, saturate additions at `ULLONG_MAX`, and match all completion-log conversions to `%llu`. Add GNU89 regression coverage above `INT_MAX`, at the saturation boundary and at zero increment, with source assertions pinning production fields/updates/formats.
- Exact-head p910nd Actions and XY-C1 target build remain required; this is not a physical printer validation.

---

## 2026-11-29 — Clean up p910nd PID ownership on protocol database failure

- The optional `USE_GETPROTOBYNAME` listener build had a fatal `getprotobyname("tcp")` branch after PID publication. If both tcp6 and tcp protocol lookup failed, it exited without retiring the PID marker or freeing the listener address list/lock, despite the other listener failures now cleaning these resources.
- Add the same owned-marker, address-list and lock cleanup before this fatal exit. Extend the p910nd source contract to pin the optional branch as well; no hardware or target build result is inferred.

---

## 2026-11-29 — Fail p910nd startup when PID-file write or flush fails

- The daemon previously ignored both `fprintf()` and `fclose()` results after creating its PID marker. A full filesystem or delayed stdio flush error could therefore let the printer server start with an empty/partial PID file, breaking stop/status ownership.
- Added a bounded publication policy: always close the stream, require both record-write and close/flush success, unlink a partial marker on either failure, and preserve the first write/close errno. The production path now releases the singleton lock and exits nonzero when publication fails; an open failure also releases the lock.
- Added injected GNU89 ASan/UBSan cases for success, write failure, close/flush failure, dual failure precedence, cleanup failure errno preservation and invalid arguments. The p910nd workflow compiles these with the existing SIGPIPE/I/O suite; exact-head Actions and XY-C1 remain the integration gate. No physical printer test is claimed.

- Build integration follow-up: added `p910nd_pidfile_policy.h` to the daemon target's Makefile prerequisites and pinned that dependency in the source checker, so incremental builds cannot leave the production object stale after policy changes.

- Exact p910nd run `#46241445971` passed the new sanitizer-backed PID-file fault-injection cases, then the source checker failed because its whitespace normalizer left single spaces while assertions expected compacted tokens. The checker now uses its existing comment/whitespace-stripping C normalizer for the policy header; no production behavior changed in this correction.

- Exact p910nd run `#46241528426` passed the new PID-file sanitizer/fault-injection binary and then exposed one more source-contract normalization mismatch: the PID publication expression was compared without spaces against a single-space normalizer. The server lifecycle assertion now uses the existing C comment/whitespace normalizer; production source is unchanged in this checker correction.

- The first checker normalizer follow-up still failed on exact run `#46241675565`: it ran C comment stripping after collapsing source newlines, so a `//` comment consumed the rest of the single-line normalized function and hid the PID call. Run comment removal on the original source slice (preserving line boundaries) before whitespace removal; the new optional protocol-database cleanup is now covered by the same source contract.

---

## 2026-11-29 — Remove p910nd PID markers on listener startup failure

- After acquiring the singleton printer lock and publishing its PID, p910nd previously exited on getaddrinfo failure or after exhausting all socket/bind/listen candidates without unlinking the PID file. Fatal accept failure also left the marker published.
- Report getaddrinfo errors with gai_strerror, retire the PID marker and release the lock on all startup-failure paths, reject an exhausted listener candidate list before accept, and close/unlink/release on fatal accept exit.
- Extend the existing p910nd source contract to pin the cleanup ordering and failure paths. The GNU89 ASan/UBSan I/O/SIGPIPE policy suite remains the runtime regression; exact-head p910nd Actions and XY-C1 validation are required for integration. No printer hardware result is claimed.

- Exact p910nd run `#46241136362` confirmed the policy binary regression passes and exposed only an over-escaped source-checker search for the `accept` diagnostic. Replace the escape-sensitive literal with a stable diagnostic prefix; production source is unchanged in this follow-up.
---

## 2026-11-28 — Resolve LPD response-helper source checker signature

- Exact LPRng run on `49ca3c4d23e316f63f79dd0445865bc03728c61d` failed in the Python source contract before checking `lpd_send_client_response`: the checker searched for `static int lpd_send_client_response(` on one line, while the C source places `static int` and the function name on separate lines.
- Match the stable declaration substring `lpd_send_client_response(int sockfd` instead. This is a checker-only correction; the helper itself already releases the request buffer/socket and any owned printer descriptor when response delivery fails.
- Exact-head LPRng and AI checks must rerun; no printer hardware or XY-C1 build claim is made.

---

## 2026-11-28 — Reclaim DHCP server leases at the exact expiry second

- `oldest_expired_lease()` and `is_expired_lease()` both used strict `expires < now` comparisons. A lease whose deadline equaled the current whole second therefore remained active for one extra second and could temporarily prevent a full pool from reusing an already-ended lease.
- Both allocation and request-state checks now share an inclusive deadline predicate (`expires <= now`). The table scan also refuses a failed or out-of-range `time()` value instead of converting it to an unsigned 32-bit timestamp and treating every lease as expired.
- Added a focused GNU89 ASan/UBSan regression for before/equal/after boundaries, empty slots, failed clocks and unrepresentable timestamps. The source-contract workflow also verifies both production call sites, and XY-C1 is wired to rebuild when `leases.c` or the new policy/test changes.
- Hardware DHCP lease renewal and target MIPS/uClibc behavior remain unverified pending exact-head Build/TRX/artifact validation.

---

## 2026-11-29 — Fail LPD requests closed when client responses cannot be sent

- All 16 printer-protocol response writes in `processReq()` previously ignored the bounded send helper's error return. A disconnected/half-closed client could therefore leave the request loop running or retain an acquired printer descriptor after response delivery had already failed.
- Added one response adapter that checks every send, frees the pending request buffer, closes the client socket, and resets/closes an acquired printer on failure while preserving the original send errno. both READ response-header and response-body failures also release the allocated read buffer.
- Extended the LPRng source contract to require all 16 call sites to check the adapter and prohibit raw send-helper calls in the request handler. Existing GNU89 ASan/UBSan socketpair coverage exercises SIGPIPE suppression and EPIPE; exact-head Actions are required for this integration. No local target build or printer hardware result is claimed.

---

## 2026-11-29 — Remove stale LPD PID files on every post-publication startup abort

- The optional raw-print listener's socket, SO_REUSEADDR, bind, listen and FD_SETSIZE failures all occur after `update_pidfile()` succeeds, but their fatal exits left `/var/run/lpdparent.pid` behind. The LPR listener FD_SETSIZE guard had the same stale-marker path.
- Added PID-file unlink to all six post-publication abort branches. The exact-source startup checker now requires unlink-before-exit for the raw listener failures and the combined LPR FD limit check. The process still exits nonzero and the OS closes the partially initialized sockets.
- Exact-head LPRng/AI and XY-C1 build/TRX/artifact checks remain required; no router runtime claim is made.

---

## 2026-11-29 — Propagate all required LPD listener startup failures

- The primary LPR socket create/bind failures exited with status 0, making PID 1/RC treat a daemon that never opened its required listener as a successful start. The secondary ASUS socket create/bind failures also exited 0 after the LPD PID file had been published, leaving a stale marker to reconcile on the next start.
- All four required socket create/bind failures now exit nonzero. The secondary ASUS paths unlink the already-published PID file before exit; the secondary listen failure is checked separately. The exact-source regression requires each error branch and its cleanup.
- Exact-head LPRng, AI and XY-C1 Build/TRX/artifact checks are required; no live network listener behavior is claimed.

---

## 2026-11-29 — Fail startup when the ASUS LPR listener cannot listen

- The primary LPR listener checked `listen(sockfd, 15)`, but the secondary ASUS LPR listener on port 3838 ignored the `listen(sockfd_ASUS, 15)` result and continued into `select()`. A failed listen therefore left the daemon reporting startup success while that service port was unavailable.
- Check the secondary listener result, log the port-specific error, remove the PID file published earlier in startup, and exit nonzero. The exact-source LPRng regression now requires the checked listen and PID-file cleanup.
- Exact-head LPRng/AI and XY-C1 firmware validation are required; no live port 3838 or router-runtime claim is made.

---

## 2026-11-29 — Match LPD cleanup checker to existing cancel syntax

- Exact LPRng run `46239542084` on `790fd949dbbbe5064e993157f3dda2bdede7616a` passed all six GNU89 ASan/UBSan binaries and the 12-path reset/close assertions, then failed only because the checker expected `if (bCancel == TRUE)` while the legacy source spells it `if(bCancel == TRUE)`.
- Corrected the source-contract spelling to match the existing CLOSE/cancel branch. No production behavior changed in this checker-only fix; exact-head rerun required.

---

## 2026-11-29 — Return the real close result from LPD closesocket

- `closesocket(int)` declared an integer result but discarded `close(sockfd)` and fell off the end of the function. Any caller that consumed the return value observed undefined behavior instead of the OS close status.
- Return `close(sockfd)` directly and assert the return contract in the LPRng source checker. Existing call sites that intentionally ignore the status keep their behavior; error-reporting callers can now safely inspect it.
- Exact-head GNU89 sanitizer/source-contract and firmware validation remain pending; this one-line runtime correction does not claim printer hardware validation.

---

## 2026-11-29 — Close the LPD printer descriptor on request-abort cleanup

- LPD's malformed-packet, socket-read, allocation and printer-I/O error paths reset an already opened printer port but never closed `fdPRN`. Each aborted client request could therefore leave the kernel printer descriptor held after `processReq()` returned.
- Added one shared reset-and-close helper for the 12 `chPortOpened` error exits. It resets while the acquired descriptor is valid, closes it, and sets the global descriptor to `-1`; the normal CLOSE command also clears the global after its existing close.
- Extended the exact-source LPRng regression to require reset-before-close-before-invalidate ordering and all 12 error-path call sites, while preserving the separate user-requested cancel reset. GNU89 sanitizer suite and exact-head source contract must pass; no printer hardware runtime is claimed.

---

## 2026-11-29 — Update LPD READ source contract for fail-closed ioctl results

- Exact LPRng run `46239306272` on `c6f06a8daaccae4f69ae72912b421694b66a5d0d` passed every GNU89/Werror/ASan/UBSan binary, including the extended printer status/write/read-count suite. The Python source contract then failed on its obsolete assertion for the removed `res_fread > len` branch.
- Replaced that stale check with the actual `lpd_printer_read_count` call and a policy-level upper-bound assertion. The negative, errno-less and over-reported read cases are already covered in the compiled policy suite; rerun the exact source checker.
- No production source behavior changed in this checker-only correction.

---

## 2026-11-29 — Reject failed and oversized LPD printer reads

- `LPREADDATA` handled an over-length count but treated a negative ioctl result as an empty successful read, returning a zero-length response and keeping the request alive. Added a bounded result validator that preserves a real ioctl errno, maps errno-less failures and over-reports to `EIO`, while retaining zero-byte reads as valid.
- The READ command now validates the result before using it as a buffer index or response length; errors release the response buffer/socket state and reset an opened printer as in other protocol failures.
- Extended the existing GNU89 ASan/UBSan policy regression with zero/partial/full, negative, errno-less, oversized and invalid-argument cases. The exact-source contract requires the production integration.
- Exact-head LPRng and AI/XY-C1 checks are required; no local firmware build or hardware printer runtime is claimed.

---

## 2026-11-29 — Align LPD source contract and roadmap size after printer I/O hardening

- Exact SIGCHLD workflow `46238976751` on `3f02ea41f0a4b1eef01471faa9b096ab714c4035` passed all six GNU89 ASan/UBSan policy binaries, including the new printer status/write test. The Python source contract then correctly detected that adding a fail-closed OPEN response added two response sends; updated its expected production call count from 15 to 17.
- AI docs run `46238976686` on the same SHA reported `REFACTOR_ROADMAP.md` at 131231 bytes, 159 bytes over the 131072-byte limit. Removed the redundant new printer-I/O summary from the already-near-limit row; the concrete change remains recorded in `dev_log.md`.
- Both exact-head checks require reruns; no source or test behavior changed in this correction.

---

## 2026-11-29 — Fail closed on LPD printer status and write byte counts

- LPD ignored `LPGETSTATUS` failures, so an initialized zero status was interpreted as a ready printer. During writes, a failed `LPWRITEDATA` ioctl could return -1 and the retry path computed a 4097-byte remainder and `write_buf[-1]`; an oversized return could similarly push the next pointer beyond the chunk.
- Added an injectable status-query policy that clears stale status and accepts only a successful ioctl. The OPEN command now closes the printer descriptor and reports open failure on status-query errors, and closes it on an occupied printer response. Every write count is range-checked before advancing the per-chunk offset; failed/over-reported writes stop the transfer without unsafe pointer arithmetic.
- Added GNU89 ASan/UBSan coverage for status failures, errno-less and unexpected positive returns, invalid inputs, partial/zero/full writes, negative writes and oversized write counts. The exact-source checker and LPRng SIGCHLD workflow compile/run the new test.
- Exact-head LPRng, Process, AI, NVRAM and XY-C1 Build/TRX/artifact checks are required; no local firmware build, printer runtime or hardware L4 claim.

---

## 2026-11-29 — Load LPD send policy before checking SIGPIPE contract

- Exact LPRng run `46238426183` on `bdbfc284cd445365bdd90126d5c46fe4ba52c4ac` compiled and passed all five GNU89 ASan/UBSan binaries, including the real socketpair disconnect test. The final Python source contract failed with `NameError: send_policy is not defined`: new MSG_NOSIGNAL assertions were placed before the existing header/test file loads.
- Moved both file loads ahead of their first use. Production source and the passing socketpair test are unchanged; the LPRng source-contract rerun is required.

---

## 2026-11-29 — Fix LPRng SIGCHLD checker variable initialization order

- Exact run `46238426183` compiled and passed the child reaper, PID-file, LPD command-length, socket short-write/EINTR and exact-child-wait regressions, then failed the final source checker with `NameError: send_policy is not defined`.
- The checker asserted the new `MSG_NOSIGNAL` adapter before reading `lpd_socket_send_policy.h` and its socketpair test source. Moved both reads to the initial input-loading block and removed the late duplicate assignments; no production source changed.
- Exact-head LPRng SIGCHLD regression rerun required. The failed run's earlier compiled tests remain valid only for its own SHA.

---
## 2026-11-29 — Prevent LPD replies from terminating the daemon on SIGPIPE

- The LPD response adapter called `send(..., 0)`, so a client disconnect during an ACK/error reply could deliver SIGPIPE. This is especially important for the busy-client path: `main()` calls `processReq()` directly in the long-lived parent instead of forking a worker.
- Route production replies through a shared `MSG_NOSIGNAL` adapter. The existing bounded short-write/EINTR loop now receives `EPIPE` and returns the error instead of allowing a peer-controlled signal to terminate the parent daemon.
- Added a real UNIX socketpair regression with SIGPIPE set to its default disposition and temporarily blocked; it asserts that a disconnected peer returns `EPIPE` and does not leave SIGPIPE pending. The exact-source checker requires the production adapter and the new regression.
- Exact-head LPRng SIGCHLD, Process, AI, NVRAM and XY-C1 Build/TRX/artifact validation remains pending; no local MIPS build, printer runtime or hardware L4 claim.

---

## 2026-11-29 — Align the Networkmap source checker with the 16-byte fixture

- Static review of the checker after the partial-write fixture correction found its source contract still required `fake_send_script[2] = 7`, although the corrected test intentionally accepts 8 bytes on its third call to cover the full 16-byte HTTP request.
- Updated the expected fixture literal to 8; this is a checker-only correction. The current Actions for the earlier SHA are not evidence for this revision, so exact-head CI is still required.

---
## 2026-11-29 — Update Networkmap socket test output contract

- Exact Networkmap run on `ad8ba19a16d0a07a560a29ba94d2b715ae5ab87e` compiled and passed the expanded sanitizer test, including the corrected 16-byte partial-write fixture. The final source checker failed only because its expected stdout marker still named the earlier timeout-only test after the test was expanded to cover complete HTTP writes.
- Updated the checker to require the new precise pass marker. Production and sanitizer tests passed in the parent run; exact-head source-contract rerun is required.

---
## 2026-11-29 — Complete the short-write test payload

- Static review before the exact-head Networkmap run completed found the new HTTP short-write fixture scripted 3 + 5 + 7 bytes, but the request literal is 16 bytes (`GET / HTTP/1.1\r\n`). Corrected the third fake send to accept the final 8 bytes; the production send-all loop was unchanged.
- The in-flight run on parent SHA `192c4b0e729d2e35a1caa9ccc30d4bc1bea7a8ba` still evaluates its original fixture and may fail; the new SHA reruns the same test.

---
## 2026-11-29 — Handle partial TCP writes in Networkmap HTTP discovery

- `http_query()` treated every nonnegative `send()` result as a complete HTTP request. TCP is a byte stream and `send()` may accept fewer bytes than requested; the code then read from the peer even though the request might be truncated.
- Added an injectable `networkmap_socket_send_all_with()` helper: it advances across short writes, propagates `EINTR`/other errors, converts a zero-byte write to `EPIPE`, rejects impossible over-reports and validates the descriptor/buffer. HTTP discovery now waits for a complete request or aborts the probe while preserving errno.
- Extended the existing GNU89 sanitizer regression for multi-call short writes, zero progress, interruption and invalid arguments, plus source ordering checks that the response read follows the complete-send helper. Exact-head Networkmap and XY-C1 validation required.

---
## 2026-11-29 — Correct Networkmap timeout ordering checker

- After correcting the workflow push/pull_request path duplication, exact Networkmap run `46238024156` passed all sanitizer tests and the pre-existing source contracts. Its newly appended timeout ordering contract then failed because it searched for the enclosing `if (` token starting at the inner helper-call token, which is necessarily several characters later.
- Changed the checker to locate the complete `if (networkmap_socket_set_timeouts_with(...` expression as its anchor and assert close/return happens before the first network I/O. Production socket-timeout behavior and its GNU89 ASan/UBSan test had already passed this run.
- Exact-head Networkmap Actions must rerun; no router build status inferred from the older SHA.

---
## 2026-11-29 — Correct Networkmap timeout workflow path filters

- Exact Networkmap run `46237892080` compiled and passed all seven sanitizer binaries, including the new socket-timeout test, but the final source checker failed because the timeout header/test paths had been inserted twice in the `push` filter and not at all in `pull_request`.
- Normalized the workflow so each new path appears exactly once under both push and pull_request; the existing source contract now checks this one-per-event requirement.
- Exact-head Networkmap, Process inventory, NVRAM audit and XY-C1 Actions must be checked on the new commit; the older `5a97d05` run remains a path-filter-only failure.

---
## 2026-11-29 — Fail closed when Networkmap discovery socket timeouts cannot be installed

- `asus_dd_query()`, `http_query()` and `nbns_query()` ignored both `SO_SNDTIMEO` and `SO_RCVTIMEO` setup results. If the kernel rejected the receive timeout, their subsequent blocking receive could wait indefinitely; callers still treated the failed setup as an ordinary probe.
- Added an injectable GNU89 socket-option policy that validates nonzero bounded timeval values, requires both options to succeed, preserves the reported errno and maps an errno-less option failure to `EIO`. Each discovery function now closes its socket and returns failure before send/connect/receive when timeout setup is rejected.
- Added a sanitizer regression for send-option failure, receive-option failure, errno-less failure, invalid descriptor/timeval and successful two-option setup. Wired the test and exact-source ordering contract into `networkmap-signal-stability.yml`; exact-head router validation pending.

---
## 2026-11-29 — Preserve PGP sender abort status

- Review of the new Pgp_send common error label found that unconditionally assigning `JFAIL` overwrote deliberate `JABORT` results from MD5/PGP operations such as a local file read failure. Changed the fallback assignment to set `JFAIL` only when no more specific nonzero status was already produced.
- Added an exact-source assertion that the error path preserves pre-existing status values while still failing closed when status was zero.
- Exact-head GNU89 ASan/UBSan and XY-C1 validation are required.

---
## 2026-11-29 — Check Pgp_send framing, flush and fallback writes

- A targeted review of `Pgp_send()` found additional unchecked I/O after the negative-read fixes: the encrypted-file size header write, socket half-close, response-tempfile close (which flushes writes), the plaintext fallback's per-line write and its two final closes were ignored. These could leave the peer framing or spool file incomplete while returning the decoder's status.
- Made the size header and shutdown fail through the common error path, checked close results for the encrypted read and response write descriptors, checked every fallback line write, and checked both fallback closes before accepting the plaintext spool. Descriptors are marked invalid before taking the error path so cleanup will not close them twice.
- Extended the exact-source contract for these write/flush/error transitions. Exact-head GNU89 ASan/UBSan and XY-C1 validation are required; no physical printer or local firmware build is claimed.

---
## 2026-11-29 — Reject failed reads while receiving the MD5 authentication response

- The exact-source LPRng workflow found that the second socket read loop in `md5_send()` could exit on a negative read and still close/accept the response tempfile as complete. The file-transfer loop earlier in the same function already guarded its negative result.
- Added an error check after the response loop; on failure it records the read error, sets `JABORT` and uses the existing descriptor cleanup path. This prevents a truncated/error response from being treated as a completed authentication reply.
- The inline source contract enumerates every `read()` loop in `md5_send`, `md5_receive` and `Pgp_send`; exact-head sanitizer and source-contract validation are required.

---
## 2026-11-29 — Preserve Pgp_decode failure reporting after success-path split

- Final review of the new Pgp_send `done:` split found that the former shared label also persisted an `error[0]` produced by `Pgp_decode()` even when decode returned without an explicit `goto error`. Added an explicit `if( error[0] ) goto error` before normal completion so generated error text is still written and reported as JFAIL, while a deliberate not-a-ciphertext fallback that clears the error retains its existing return status.
- Strengthened the inline source contract to pin that decode-error transition. Exact-head auth and XY-C1 Actions remain the required validation.

---
## 2026-11-29 — Preserve successful Pgp_send status and complete auth slices

- Exact LPRng run `46237131153` again passed the GNU89 ASan/UBSan runtime tests, then exposed a second source-contract `NameError`: the checker called `md5_send` and `md5_receive` without extracting/aliasing those function slices. Added explicit extraction for both functions.
- Reviewing the just-added Pgp_send common error status handling found a production control-flow bug: normal success fell through the `error:` label, so assigning `JFAIL` there would turn every completed send into a failure. Added an explicit successful `goto done` and a separate common return label; only error jumps now set `JFAIL`. The checker now asserts that normal completion bypasses the error label and that the error status assignment is inside that block.
- Exact-head GNU89 ASan/UBSan, workflow source contract and XY-C1 validation are required for this correction.

---
## 2026-11-29 — Correct the Pgp_send error-label source slice

- The Pgp_send cleanup patch is committed, but review of its generated workflow assertion found that the Python string used a literal backslash-plus-`n` rather than the newline before the C `error:` label. Corrected the source-slice anchor before treating the source contract as meaningful.
- Exact-head LPRng authentication and XY-C1 reruns remain pending.

---
## 2026-11-29 — Fail closed on Pgp_send descriptor and cleanup errors

- The exact-host LPRng source contract exposed that `Pgp_send()` had an uninitialized `fd`, continued after `Checkwrite()`/`Checkread()` failures in its not-a-ciphertext path, and its common error label wrote/closed `tempfd` even when opening the error tempfile failed. Several post-encode failures also returned the prior success status.
- Initialized descriptor state, made either nested open failure abort immediately, checked the error-report writes, closed only initialized descriptors at the common error label, and made every path reaching that label return `JFAIL`. The error-line splitter now advances from the current cursor rather than repeatedly searching the first line.
- Extended the LPRng source contract to require these fail-closed descriptor and status invariants. Host sanitizer and exact-head source-contract reruns are required; no router build claim.

---
## 2026-11-29 — Correct the AliyunDrive procfs fallback fixture

- Exact lifecycle run `46236713607` showed the fallback correctly failing closed: the synthetic unrelated PID 23456 `/proc/PID/stat` fixture had only 19 fields after `comm`, not the required 20. The candidate daemon had already been found and identity-validated, but the incomplete unrelated fixture made the whole inventory UNKNOWN.
- Added the missing stat field. Kept the failure diagnostic with process/identity context to make future procfs fixture regressions actionable. No production-source change in this correction.
- Exact-head AliyunDrive workflow rerun required.

---
## 2026-11-29 — Finish LPRng negative-read regex correction

- The first workflow correction extracted `Pgp_send()` but left the tail of the raw regex double-escaped after the captured variable. Corrected that remaining segment so the source contract matches whitespace and `if (var < 0)` rather than literal backslashes.
- No production change; exact-head sanitizer and source-contract rerun still required.

---
## 2026-11-29 — Repair LPRng authentication source-contract guard

- Exact-head auth run `46236406879` compiled and passed the GNU89 ASan/UBSan runtime tests, then failed the final inline source contract with `NameError: pgp_send is not defined`. The new Python raw regexes also had double escapes, so whitespace/read-loop matching would not work after the missing slice was fixed.
- The source contract now extracts the `Pgp_send()` slice through `Pgp_receive()` and uses single-backslash raw regexes to enumerate `while ((var = read(...)) > 0)` loops and require a negative-read guard immediately after each loop. No production C changes in this follow-up.
- Exact-head workflow rerun is required; prior runtime PASS applies only to its recorded source SHA.

---
## 2026-11-29 — Reconcile AliyunDrive long-name pidof false negatives

- BusyBox 1.24's `find_pid_by_name()` disambiguates a truncated 15-byte `comm` value by consulting `/proc/PID/cmdline`. When argv data is unavailable, a still-running `aliyundrive-webdav` can be omitted and `pidof` returns its normal no-match status; the launcher previously treated that as confirmed ABSENT.
- On the ABSENT path, added a procfs reconciliation for the truncated comm prefix that requires the configured executable inode, current UID and stable starttime. Disappeared entries are skipped; extant unreadable/malformed candidates and foreign-UID matches return UNKNOWN. This prevents duplicate startup and false successful stop when pidof cannot see the daemon's argv.
- Added lifecycle cases for pidof false-negative recovery, unreadable candidate fail-closed behavior and a different executable sharing the same comm prefix. Exact-head AliyunDrive Actions and XY-C1 verification are pending.

---
## 2026-11-29 — Guard every LPRng auth read loop against silent truncation

- A final review of the adjacent authentication code found another class of partial-transfer bug: positive-read loops in `md5_send()`, `md5_receive()` and `Pgp_send()` could complete their loop on a negative read without distinguishing an I/O error from EOF.
- The current source now checks negative results after every such loop and takes the relevant error path with `JFAIL`. The PGP send path also tracks valid descriptor cleanup; no negative or uninitialized fd is used by its common error-report branch.
- Strengthened the dedicated LPRng workflow to enumerate all `while(read())` loops in each of these three functions and require an immediate negative-read guard after every loop. This protects against reintroducing silent EOF handling by adding a new stream loop.
- Host sanitizer tests previously passed on the earlier exact-head MD5/receive-staging slice; this all-loop source-contract change needs its own exact-head Actions run.

---

## 2026-11-29 — Remove LPRng authentication secrets from debug logs

- Follow-up review found that removing the raw key from `md5key()` was incomplete: `md5_send()` and `md5_receive()` still logged the shared `destkey`, challenge-derived intermediate values and authentication response hashes; `Pgp_get_pgppassfd()` logged the plaintext `PGPPASS` environment value.
- Removed the sensitive MD5 challenge/key/file-hash/response diagnostics and the raw PGP passphrase diagnostic while retaining non-content lifecycle/error logging. Extended the exact-source regression contract to forbid these diagnostic markers.
- Aligned the LPRng workflow push/pull_request path coverage for both MD5 policy headers and removed a duplicate push path. Exact-head host and XY-C1 Actions are required; no local build, printer runtime or device L4 result is claimed.

---

## 2026-11-29 — Abort MD5 receive when spool staging open fails

- `md5_receive()` reported a failed `Checkwrite()` for its incoming spool file but continued consuming the socket. If the transfer was empty, it could later reopen and digest stale content already at the tempfile path rather than aborting the failed receive.
- Added an immediate `goto error` on the failed staging-file open. The descriptor starts at -1 and the shared error path closes it only when valid, so this exits safely before reading the socket.
- Extended the LPRng auth workflow's source contract to require that the failed-open branch terminates before the first socket read. No other MD5 send/receive semantics changed.
- The prior LPRng MD5 workflow run #46235407525 on `8bf442276442d8fe7eeeb0f49bd6e447d0f14329` compiled and passed the ASan/UBSan policy test, but failed its Python source contract because of an escaped-newline search anchor. The rindex-based anchor correction is in `f7f7acc6d4179875e94a77b4be03a43bc73f5a1f`; it has not yet been run on an exact-head auth workflow.

---

## 2026-11-29 — Correct the LPRng MDFile source-check anchor

- Exact-head LPRng workflow #46235407525 on 8bf442276442d8fe7eeeb0f49bd6e447d0f14329 compiled the GNU89 ASan/UBSan test and passed all read-policy runtime cases. Its source-contract failed because the checker looked for a newline sequence represented as a literal backslash-n, so Python could not locate the MDFile definition.
- Replaced the escaped-newline search with rindex() for the actual MDFile definition and a forward search for the next hexstr definition. This is a checker-only correction; no production source or regression logic changed.
- On 8bf442276, AI handoff #46235407477 and Process lifecycle #46235407536 passed; LPRng SIGCHLD #46235407564 passed; NVRAM #46235407492 and XY-C1 #46235407510 were still pending/in progress at last poll. The source checker needs exact-head rerun.

---

## 2026-11-29 — Stop logging LPRng shared authentication keys

- `md5key()` emitted the complete key-file value through `DEBUG1("md5key: key '%s'", keyvalue)`. Any build/runtime configuration with this diagnostic enabled exposed the shared authentication secret in the printer daemon log.
- Removed the secret-bearing diagnostic and extended the LPRng auth workflow source contract to reject its reintroduction. Key parsing, return values and the MD5 challenge exchange are otherwise unchanged.
- The previous MD5 file-read source-contract failure was confined to its checker anchor; the read-policy compile/sanitizer and runtime regression both passed on SHA `b2c39ce`. Key-buffer safety was added on `02e0adbe`; this commit adds a separate credential-confidentiality hardening check.

---

## 2026-11-29 — Anchor LPRng MDFile source check at its definition

- Exact-head LPRng auth workflow #46235094123 on `b2c39ce930524e74c2bcf0a587e64488a36c8b98` compiled the GNU89 ASan/UBSan regression and passed every injected read-failure test. It failed only in the Python source-contract step: the slice used `source.index(" char *hexstr")`, which matched the earlier forward declaration before the MDFile definition, yielding an empty source slice.
- Anchor the contract at the exact MDFile function definition and find the following hexstr definition from that offset. Production code and the sanitizer test are unchanged.
- In the same push, LPRng SIGCHLD #46235094061, AI handoff #46235094116, Process inventory #46235094049, NVRAM audit #46235094034 and Process lifecycle #46235094031 all passed. The separate key-buffer fix is in `02e0adbe` and will be verified together with this corrected harness on a new exact-head run.

---

## 2026-11-29 — Keep LPRng MD5 authentication key buffers terminated

- `md5_receive()` passed `KEY_LENGTH` (16) as the size of a 256-byte stack `keybuffer`; `md5key()` could fill all 16 bytes without a trailing NUL. The subsequent `strpbrk()`/`safestrlen()` scanned uninitialized stack bytes, and key strings longer than 16 bytes were silently truncated before parsing.
- Added a bounded key-copy policy that always reserves a terminator and rejects values that do not fit rather than truncating. `md5key()` now validates its destination and uses the helper; the receive path passes the actual `sizeof(keybuffer)` so the full keyfile value is parsed consistently with the send path.
- Extended the GNU89 ASan/UBSan LPRng regression with exact-fit, overflow, empty-string and invalid-argument cases. Updated the source contract, dedicated workflow trigger filters, and the XY-C1 target filter for the new header (also removed a duplicate read-policy path entry).
- The independent MD5 file-read fail-closed change is in parent `b2c39ce930524e74c2bcf0a587e64488a36c8b98`; this key-buffer correction needs new exact-head host and target checks.

---

## 2026-11-29 — Fail closed on incomplete LPRng MD5 file reads

- LPRng's `MDFile()` stopped on every negative `read()` result and finalized the digest as though it had reached EOF. A storage/read error or sustained EINTR could therefore turn a truncated file into a normal-looking digest and let the MD5 authentication flow continue with incomplete input.
- Made `MDFile()` return an explicit error, added a bounded eight-consecutive-EINTR read policy that resets after positive progress, and only finalizes/copies a digest after real EOF. Both MD5 send and receive paths now abort on read failure; the receive path closes its descriptor before returning failure.
- Added a standalone GNU89 ASan/UBSan regression for the retry boundary, repeated-EINTR exhaustion, progress reset, EIO preservation, oversized callback results and invalid arguments. Added a dedicated CI workflow with source-contract assertions and included the new production header in both XY-C1 build path filters.
- Parent SHA `b87958d757427812800dd161a3092db3f61efaff`: storage-hotplug #46234725998, AI handoff #46234725989 and Process inventory #46234726050 PASS. XY-C1 run #46234532228 for product source `1e935140` remained in progress at last inspection; it is not evidence for a later source SHA. No local build or device L4 result is claimed.

---

## 2026-11-29 — Include the lock validator in the mountpoint fixture

- Exact-head storage-hotplug run #46234532220 on `1e935140c682455126a6f8a7d93263e0a182bd8b` passed the new filesystem-module foreign-owner/multi-link cases but failed the existing `storage_mountpoint_inventory.sh` when it sourced `automount_acquire_mountpoint_lock()` alone. That function now intentionally calls the shared `func_validate_lock_file()`, which the standalone fixture had not extracted.
- Updated both the normal and symlink mountpoint-lock fixture extractions to source the validator together with the mountpoint function. No production source was changed. The workflow's Python source-contract fixture declarations were also added in the immediately preceding checker correction and still need exact-head validation.
- The failure is a test-fixture dependency omission, not a failed production lock decision. Re-run storage-hotplug, source-contract and BusyBox ash tests on the resulting SHA; no local shell result is claimed.

---

## 2026-11-29 — Load lock regression fixtures before storage source assertions

- Manual review of the exact-head storage workflow caught a checker wiring defect introduced with the owner/hardlink tests: the source-contract block read `module_test` and `spindown_test` before assigning either fixture. The later spindown assignment was below the assertion site, and the module fixture had no earlier assignment.
- Load both test files next to the production automount source before checking the injected foreign-owner and hardlink cases. The shell regressions and production scripts are unchanged.
- Exact-head storage-hotplug, AI docs, Process, HTTPD and XY-C1 workflows for `1e935140c682455126a6f8a7d93263e0a182bd8b` were still running at the time of this correction; the current SHA must re-run the source contract and both shell environments. No local test was claimed.

---

## 2026-11-29 — Validate automount and spindown lock-file ownership

- The shared `/tmp/automount_mountpoint.lock` and filesystem-module `/tmp/automount_fs_module.lock` were accepted after only checking regular-file/non-symlink status. A local user can pre-create a regular file and hold its advisory lock, blocking root filesystem hotplug or disk-spindown work; hardlinks can alias the lock inode outside its intended namespace.
- Added owner/link validation to the automount module-load and mountpoint lock paths and to spindown's shared mountpoint path: the file must belong to the caller's effective UID, have exactly one hard link, and be set to mode 0600 before open/flock. All three paths fail closed before acquiring an untrusted lock.
- Extended shell regressions with injected `stat -c %u/%h` responses for foreign ownership and multiple links, asserting no `flock`, `modprobe` or `hdparm` side effect. The storage-hotplug workflow runs these tests in host shell and BusyBox ash; XY-C1 trigger paths already include both production scripts.
- Parent SHA `5d915648`: MTD lock-directory regression, AI handoff, Process inventory, HTTPD security and GPIO startup checks PASS. XY-C1 #46234068594 had completed host/source checks and was building; TRX/artifact remained pending. No firmware L3 or device L4 result is claimed.

---

## 2026-11-29 — Reject foreign-owned MTD storage lock directories

- `mtd_storage.sh` previously checked only whether `/tmp/.httpd-private` was a real directory, then applied `chmod 700`. That does not change ownership: a user who pre-created the directory remains its owner and can replace the root storage lock namespace or race the predictable lock-file open.
- The script now obtains the effective UID and directory owner, validates both numeric results, and fails closed on lookup errors or an owner mismatch before chmod or lock acquisition.
- `mtd_storage_save_retry.sh` injects a foreign owner from its `stat -c %u` shim and asserts the save aborts without issuing an MTD write. The existing storage-hotplug workflow runs this regression in both the host shell and BusyBox ash; XY-C1 already watches the production script path.
- At the previous checkpoint, QMI bounded-EINTR, Process inventory and NVRAM audit all passed on exact SHA `384b9fab`. The AI docs check failed only because the root log had 121 records; this commit performs the required rolling-window catch-up, preserving the oldest 102 records in part-044 and retaining the newest 20.

---

## 2026-11-29 — Correct QMI EINTR fixture state and handoff checkpoint

- Exact-head USB/QMI run #46233477426 on `c8ae1fbe2a1819acd7c7b96b9ea7de5256763ac8` passed the earlier modem identity, WAN, credential, atomic-status publication and QMI credential integration checks, then failed only in the new short-write fixture: it left eight synthetic EINTR events queued after the final byte. Disable the injected partial-write mode when the final byte is emitted.
- Exact-head AI handoff run #46233477403 found the rewritten live handoff omitted the required mandatory-checkpoint wording/section. Restore the canonical checkpoint semantics and all required section headings; do not relax the validator.
- Process inventory #46233477370 passed. NVRAM audit #46233477383 and XY-C1 #46233477459 were still in progress at the last inspection. This is a focused test/contract correction; production QMI retry logic is unchanged.

---

## 2026-11-29 — Bound QMI status-file EINTR retries

- `modem_qmi_status_file_publish_pending()` and `modem_qmi_status_file_read()` retried interrupted writes/reads indefinitely. These operations establish the global modem-session recovery marker and read CID/PDH state; a signal storm could pin the RC/hotplug path instead of returning a retryable error.
- Reused `rc_io_retry_policy.h` to cap consecutive `EINTR` retries at eight and reset the budget only after positive I/O progress. Both status-file reads (including the overflow probe) and pending-marker writes now propagate exhausted `EINTR`; failed marker writes remove the staging file and never publish success.
- Added injected GNU89 regression cases for retry exhaustion, the success boundary, interrupted short-I/O progress and the overflow probe. The USB modem workflow now pins the source integration. A local sparse clone could not be created because the GitHub clone endpoint was unreachable; exact-head Actions are required for host and target validation.

---

## 2026-11-29 — Use the next function signature as the QDMA checker boundary

- Follow-up to the source-extraction repair: use the next function's signature directly as the slice terminator rather than a newline escape. This keeps the checker independent of line-ending encoding while excluding the preprocessor-sensitive remainder of the source file.
- The exact-head QDMA sanitizer/source contract must pass on this result; XY-C1 firmware validation is running separately against its own exact source SHA.

---

## 2026-11-29 — Bound QDMA TX source-contract extraction to its function

- Exact-head QDMA workflow #46232723914 on `b849fd22fd4861c09ed2d15bc376d4c284d98321`: both GNU89 ASan/UBSan binaries passed, including descriptor reclaim and queue-index boundary cases. The Python source contract then failed because its raw-brace scanner parsed `ei_qdma_start_xmit()` across conditional-compilation branches and reported an unterminated function.
- Replaced that one extraction with a bounded source slice ending at the next top-level `ei_qdma_xmit_housekeeping()` definition. The queue-policy ordering assertions remain unchanged.
- Exact-head QDMA regression and XY-C1 Build/TRX/artifact validation are pending for this checker repair. No local firmware or hardware result is claimed.

---

## 2026-11-29 — Reject inconsistent QDMA TX queue table dimensions

- Exact-head QDMA workflow #46232590055 on `a13dff387f28aade738e9cc901b0a497b7a55bee`: descriptor-reclaim sanitizer regression PASS; new queue-mapping regression exposed an incomplete total-table boundary case. The helper validated only the selected index, so an undersized global table could accept queue 0 although the configured GMAC1+GMAC2 queue dimensions could not fit.
- Tightened the policy to reject inconsistent total-vs-device queue counts before resolving either GMAC's local queue; added no-output-mutation assertions for inconsistent configurations and updated the source contract. Production call site remains gated before its first per-ring array access.
- Exact-head QDMA workflow and XY-C1 Build/TRX/artifact validation are pending for the corrected policy.

---

## 2026-11-29 — Validate QDMA TX queue mapping before ring-array access

- Parent main SHA: `b591161961a8d0c21d392dbc61647009257c9d6c`. QDMA TX derived `ring_no` directly from the device-local `skb->queue_mapping` plus the GMAC2 queue offset, then indexed `free_txd_num[ring_no]` and free-list state without checking the interface identity or the configured per-device queue count.
- Added a pure queue-index policy that validates GMAC1/GMAC2 identity, the corresponding device-local queue bound and the final global ring bound before publishing an index. Invalid pairs drop and free the skb while accounting a TX drop, without dereferencing the ring arrays. Added GNU89 ASan/UBSan boundary cases and extended the QDMA source/workflow checks; XY-C1 filters include the production policy header.
- Exact-head QDMA host/source and XY-C1 Build/TRX/artifact checks are pending. No local target compile or physical-router result is claimed.

---

## 2026-11-29 — Validate QDMA descriptor reclaim pointers before release

- Parent main SHA: `66ebe51ababa9a3ca9fe93c8b3d542d3468b23d8`. QDMA completion housekeeping trusted the hardware QTX_DRX_PTR and each descriptor NDP as pool indexes. An out-of-range or unaligned pointer could underflow base subtraction and index `txd_pool`, the page-mapping table or `skb_free` out of bounds; a corrupt NDP cycle could trap NAPI in an unbounded loop. Queue mapping silently mapped an unknown descriptor to queue zero.
- Added strict DMA-address-to-index validation and a descriptor-count traversal bound. Housekeeping preflights the full outstanding chain and every descriptor's queue mapping before mutating any free list, DMA mapping, skb ownership or release cursor. Invalid/cyclic chains fail closed with `-EIO`; unknown queue mappings return -1. Also guard the optional GE2 netdev before waking its TX queue because pseudo-device registration may fail and leave it NULL.
- Added GNU89 ASan/UBSan regressions for valid first/last addresses, below-pool, unaligned, one-past-end and invalid parameters, plus cyclic-walk exhaustion. A source contract verifies preflight precedes reclaim mutation. XY-C1 path filtering includes the new production policy header.
- Exact-head QDMA regression, source contract and XY-C1 Build/TRX/artifact checks are pending. No local compile, firmware or hardware result is claimed.

---

## 2026-11-29 — Align RAETH source assertions with whitespace-free normalization

- Exact-head RAETH run #46231952161 on `11f9a1c491fc5a8f211a4c906a6ee6eaef1464fe`: the GNU89 ASan/UBSan regression passed, but the source checker still failed because two expected C snippets retained spaces after their source bodies had been normalized with `"".join(split())`.
- Corrected the rollback-loop and timeout reset-span expected tokens to the same whitespace-free form. No production source changed in this checker-only repair.
- Re-run the exact-head RAETH sanitizer/source contract is required; XY-C1 firmware validation remains pending on the source commits containing the PDMA and QMI changes.

---

## 2026-11-29 — Normalize PDMA rollback helper call assertions

- Tightened the new rollback-span source contract to remove all whitespace before checking a multi-line C helper call. This avoids treating an ordinary newline after `(` as a behavioral difference while retaining exact checks of the busy-vs-CPU-owned reset-span arguments.
- Host sanitizer and source-contract Actions on the exact resulting SHA remain authoritative; no target build is implied by this checker-only change.

---

## 2026-11-29 — Bound QMI global-lock EINTR retries

- Parent main SHA: `23da589f9f9fca371c657adb69ec25b93a0aad33`. QMI ownership and CID/PDH transitions are serialized by `modem_qmi_session_lock_acquire()`, but blocking acquisition and explicit unlock retried `flock()` on EINTR indefinitely. A repeated signal stream could pin WAN start/stop or USB hotplug inside the global critical section.
- Added one injectable flock adapter with at most eight consecutive EINTR retries. Acquisition closes and fails closed when the budget is exhausted; release always closes its descriptor after bounded unlock failure, allowing the kernel to drop the flock. Non-EINTR errno is preserved.
- Added GNU89 cases for success at the retry boundary, exhaustion, immediate EACCES and invalid callbacks. USB source-contract assertions cover both lock paths; an XY-C1 detector regression ensures this production header invokes target build validation.
- Exact-head USB modem, AI handoff and XY-C1 Build/TRX/artifact checks are pending on the resulting SHA. No local host, firmware or hardware result is claimed.

---

## 2026-11-29 — Fix PDMA diagnostics and target-build input coverage

- Parent main SHA: `d4830bbe5848e08c7228991e5e4e0a076d1a1b1a`. Exact-head RAETH host regression #46231364639 PASS and AI handoff #46231364641 PASS on the preceding source; the prior RAETH checker false-positive was corrected by central-reset assertion in `d4830bbe`.
- Source review then found six new PDMA error diagnostics encoded as C `\\\\n` rather than `\\n`, causing literal backslash-n output. Corrected all six and extended the RAETH checker to reject a doubled escape.
- The XY-C1 workflow already included `raether_pdma.c`, but omitted both newly included production policy headers. Added both filter entries and a detector unit test requiring all three production paths to trigger target compilation.
- This commit must pass the exact-head RAETH sanitizer/source contract and XY-C1 Build, TRX and artifact stages. Parent XY-C1 run #46231227067 on `2b49d849` was still in progress at the previous poll; it is not validation of this fix. No local kernel or firmware compile is claimed.

---

## 2026-11-29 — Correct the PDMA bounded-wait source contract

- Exact-host run #46231227062 on SHA `2b49d8492a2f3f8a364d58f1cfcd6ef4bdec6493` compiled and passed the GNU89/ASan/UBSan policy binary, but the Python source contract failed because it looked for `DDONE_bit = 1` inside the page-map error block. Descriptor reset is deliberately centralized in `fe_pdma_reset_tso_descs()`, so the assertion was checking the wrong function body.
- Updated the contract to require the centralized reset call in the rollback path (the helper's DDONE restoration was already asserted separately). Also removed a duplicate push path and added the new wait-policy header to the workflow's pull-request path filter.
- Re-run the exact-head PDMA workflow; no target-kernel/XY-C1 result is inferred from the host policy test.

---

## 2026-11-29 — Bound PDMA TX descriptor waits while the TX lock is held

- The PDMA transmit path contained unbounded `DDONE_bit == 0` loops in the TSO linear-data mapper, page-fragment mapper and send routine. `ei_pdma_start_xmit()` holds `page_lock` across this path, so a stalled TX DMA engine could spin forever while monopolizing the lock and CPU.
- Added a shared 1000-poll wait policy with `cpu_relax()`. The send path preflights the head and descriptor after the packet before modifying the ring, removing the post-build wait. TSO intermediate waits are bounded; a timeout resets only descriptors already CPU-owned, and the page path unmaps all successful page chunks. The still-busy descriptor is left untouched.
- Added policy boundary tests, source-contract checks for bounded waits/preflight/timeout rollback, and extended the host sanitizer workflow. Exact-head host Actions and XY-C1 build are required; no local kernel or firmware compile is claimed.

---

## 2026-11-29 — Remove an unmatched comment terminator blocking the LPRng build

- Exact XY-C1 build run #46230048777 on SHA `a69dc85f439da7ccd4c39864c8479abd2ba6f789` failed compiling `trunk/user/LPRng/src/src/common/lpd.c:1445` with `expected identifier or '(' before '/' token`. The `check_par_usb_prn()` and `checkstatus_usb_par()` definitions ended with an unmatched `*/`; the preceding printer comment was already closed on its opening line.
- Removed the stray terminator without disabling either helper, and extended the LPRng source contract to prevent its reintroduction. The same build log confirms the failure occurred before any firmware/TRX/artifact stage; no L3 claim is made for that SHA.
- The next exact-head XY-C1 build must pass compilation and all subsequent TRX/artifact checks before this LPD series is considered firmware-verified.

---

## 2026-11-29 — Tighten the PDMA rollback checker after first exact-head run\n\n- The initial PDMA TSO rollback commit created the host workflow and production fix. Review of its newly added checker caught two test-harness defects before accepting its CI result: escaped newline/backslash literals in the C lexer were over-escaped, and one source-contract assertion assumed a C loop remained on one line. The underlying production source was unchanged by this correction.\n- Corrected the lexer to recognize actual line breaks and C escape sequences, and normalized whitespace before checking the multi-line rollback loop. The exact-head PDMA workflow must now demonstrate both the GNU89 sanitizer binary and source contract pass.\n\n---\n\n## 2026-11-29 — Roll back PDMA TSO page mappings by exact descriptor slot\n\n- `fe_fill_tx_tso_frag()` previously reconstructed rollback by walking only fully completed earlier fragments and reusing the final `skb_txd_num` parity. A failed mapping after one or more chunks of the current fragment therefore leaked those earlier chunks; the stale parity could also select the wrong descriptor address/length pair for unmap.\n- Added a pure segment-ordinal to ring-descriptor/SDP-slot policy and use the original packet descriptor index to unmap every successfully mapped page chunk exactly once. The failed slot is not unmapped; all touched descriptors are reset to an empty, DMA-done state and the producer index/segment counter are restored before returning the packet error.\n- Added GNU89/ASan/UBSan coverage for SDP0/SDP1 packing, ring wraparound and invalid arguments, plus a source contract for exact rollback bounds, tuple selection and descriptor reset. Exact-head host Actions and the XY-C1 cross-build are required; no local compile or hardware result is claimed.\n\n---\n\n## 2026-11-29 — Fail safely when LPD cannot open its printer status file

- `check_prn_status()` unconditionally passed the result of `fopen("/var/state/printstatus.txt", "w")` to `fprintf()` and `fclose()`. A missing/unwritable state directory or storage error therefore dereferenced a NULL `FILE *` and could terminate the LPD worker during print-state notification.
- Added a NULL check immediately after `fopen()`, logs the filesystem error with `syslog`, and returns without disturbing printer I/O. The status file remains best-effort; failure to publish status no longer crashes the print service.
- Extended the LPRng source contract to require the open check before any write and the close only after guarded writes. Exact-head LPRng and firmware Actions are required; no printer-hardware result is claimed.

---

## 2026-11-29 — Close the printer-mode probe file before returning

- Follow-up inspection of `check_par_usb_prn()` found a second lifetime bug: the successful `status:` branch returned immediately from inside the `fgets()` loop, bypassing the common `fclose(fp)` and leaking one procfs descriptor on each successful probe. This routine is used by both the NetUSB OPEN path and raw printer open path.
- Removed the early return and let the existing `break` leave the read loop; the common `fclose(fp)` now always executes before the function's fallback return. The detected printer mode is retained in `g_useUsb`.
- Extended the LPRng source contract to ensure no return occurs in the procfs status branch and `fclose(fp)` follows the read loop. Exact-head LPRng and XY-C1 Actions are required; no printer hardware behavior is claimed.

---

## 2026-11-29 — Correct the LPD printer-mode fallback placement

- The first `d55ce3a` edit matched the prototype `int check_par_usb_prn()` rather than its definition. Exact-head LPRng CI caught this: the fallback was inserted after the existing return in `lpd_waitpid_system()` and the actual non-USBONLY probe still fell off the end. No functional pass was claimed for that attempt.
- Removed the misplaced statement from the waitpid adapter and placed `return(g_useUsb);` after the procfs probe's `#endif`, in the actual `check_par_usb_prn()` definition. Kept the source contract that requires the real function body to end with the fallback.
- Re-run exact-head LPRng, Process, AI docs, NVRAM and XY-C1 validation on this correction. The previous LPRng policy binaries passed; the failing check was the source contract. No local firmware or hardware result is claimed.

---

## 2026-11-29 — Preserve printer-mode fallback when procfs status is unavailable

- `check_par_usb_prn()` returned `int` but its non-USBONLY build fell off the end without a return whenever `/proc/sys/dev/parport/parport0/devices/lp/deviceid` could not be opened or had no `status:` line. Both LPRng and raw-printer paths call this probe; falling through a non-void C function is undefined behavior even though callers currently use the global `g_useUsb` selection.
- Added an unconditional fallback return of the existing `g_useUsb` state after the conditional probe. This preserves the default/last-known printer mode when procfs discovery is unavailable, without changing successful status parsing.
- Extended the LPRng source contract to require the fallback return to be the final statement in the function. Exact-head Actions are required; no printer hardware behavior is claimed.

---

## 2026-11-29 — Check LPD accept result before reading peer address

- The LPD listener copied `cli_addr.sin_addr` through `inet_ntoa()` before checking whether `accept()` had returned a valid client descriptor. On an interrupted or failed accept, POSIX does not provide a valid peer address, so this read stale/uninitialized stack data and updated the global client address with an invalid value.
- Moved the negative-descriptor guard ahead of peer-address formatting. Added an LPRng source-contract regression requiring every configured accept path to precede the guard and the guard to precede the address copy.
- The focused LPRng workflow will compile/run the existing GNU89/ASan/UBSan policy suites and execute the updated source contract on the exact commit. This is a small source-safety correction; no runtime hardware result is claimed.

---

