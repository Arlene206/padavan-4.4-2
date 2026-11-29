## 2026-11-29 — Restore complete handoff contract after exact-SHA validator failures

- Parent main SHA: `abbec6da9391c98de3cf69b04e29fb5805bd5cdf`; this atomic documentation repair restores the exact cross-session phrase `one atomic main commit`, required `Before context exhaustion` rule, and the missing `## Active task` / `## Verification boundary` sections while retaining the checkpoint phrases validated by the prior failure.
- Exact SHA `abbec6d` AI handoff run #46322026211 failed because `SESSION_HANDOFF.md` lacked the literal `one atomic main commit` contract. The preceding SHA `40606b6` run #46321915878 failed because the checkpoint heading/sentence did not match the required literal contract. The validator is not weakened.
- NVRAM audit #46321572279 completed SUCCESS on `1dac746`; XY-C1 #46321915967 and Process inventory #46321916036 are tied to `40606b6` and require state inspection.
- Product source did not change in this milestone. Next: verify the AI validator on this exact SHA and inspect the matching XY-C1 Build/TRX/artifact steps, then resume the next concrete P1 userland fix.
 
---

## 2026-11-29 — Match the complete AI handoff checkpoint contract

- Parent SHA: `40606b6ad53e64a245df1ab7f53a189a6f189a31`; amended the handoff checkpoint to preserve both canonical phrases required by `scripts/check_ai_handoff_docs.py`: `Mandatory handoff checkpoint` and `The checkpoint is mandatory; a document edit is conditional.`, while keeping the explicit end-of-session checkpoint heading.
- Exact `f6d10ca` AI workflow #46321773095 still failed for this second exact wording mismatch; the generic heading had been replaced rather than retained and the required conditional-edit sentence was omitted. The prior wording correction was therefore incomplete. This change now satisfies both exact assertions.
- Exact `40606b6` XY-C1 run #46321915967 is in progress at the MIPS cross-build job; it was launched because the XY-C1 workflow file itself was changed, which the fail-safe detector correctly treats as requiring a full build. It now includes vsftpd production source paths for future fixes. Require Build, TRX and artifact upload all PASS.
- Next: verify exact-head AI handoff checker, finish the matching-source XY-C1 build and continue any independent pending userland slice.

---

## 2026-11-29 — Trigger XY-C1 builds for vsftpd production sources

- Parent main SHA: `f6d10ca73e76912cfb2ca9e3a6d5cd14f47e3b54`; extended the XY-C1 push path filter to cover `trunk/user/vsftpd/src/**` and added detector tests that distinguish firmware source/header inputs from host-only test fixtures.
- The previous matching-source XY-C1 failure #46320510005 on `781fd47` exposed the missing `<stddef.h>` dependency in `vsf_privsock_fd_policy.h`; this is corrected in `1dac746`. But XY-C1's source path filter did not include vsftpd, so the correcting commit could not receive a matching-source build. Changes to the XY-C1 workflow itself force the detector's full build path, so the current filter/test commit also initiates validation.
- On exact SHA `1dac746`: vsftpd #46321572307 PASS; 802.1x #46321572314 PASS; Process inventory #46321572347 PASS; MiniUPnP UDP #46321572325 PASS; NFQUEUE #46321572301 PASS; select bounds #46321572281 PASS. AI handoff #46321572285 FAIL was a missing exact heading/language in SESSION_HANDOFF, corrected in `f6d10ca`; confirm its rerun. NVRAM #46321572279 was still auditing raw userland ioctls/kernel callers.
- No XY-C1 Build/TRX/artifact result on `1dac746` yet. Require exact-SHA L3 evidence.
- Next: verify this workflow/test change starts a full XY-C1 Build and completes TRX/artifact; check the corrected AI handoff contract and NVRAM audit; then resume independent userland stability work.

---

## 2026-11-29 — Align handoff checkpoint wording with the documentation validator

- Parent SHA: `1dac74697dea701007d0d284cfd128a1790dcd57`; corrected the root `SESSION_HANDOFF.md` end-of-session checkpoint heading and mandatory live-state verification language to match the canonical bootstrap/protocol contract. No source behavior changed.
- Exact `1dac746` AI handoff run #46321572285 failed because the handoff used the generic heading `Mandatory handoff checkpoint` and did not include the required phrase `Mandatory end-of-session handoff checkpoint`. This was a documentation-contract mismatch, not an application test failure.
- Exact `1dac746` PASS: vsftpd #46321572307, 802.1x #46321572314, Process inventory #46321572347, MiniUPnP UDP #46321572325, NFQUEUE #46321572301 and select bounds #46321572281. NVRAM #46321572279 remained in the raw ioctl/kernel-caller audit step. XY-C1 was not triggered by the vsftpd-only source change because its path filter did not yet include vsftpd; old XY-C1 #46320510005 is a different SHA and its failed build must not be used as L3 evidence.
- Next: verify this handoff correction; add vsftpd source inputs to XY-C1's production-input path gate so standalone vsftpd fixes receive exact-source firmware compile validation, then inspect the latest build/TRX/artifact.

---

## 2026-11-29 — Make the vsftpd privilege-socket policy header self-contained

- Parent main SHA: `e4346a622d168025917fc246579e3e48c3dffc3c`; added `<stddef.h>` to the SCM_RIGHTS policy header, standalone-header compile fixture and updates to the existing vsftpd stability workflow/source contract.
- Previous XY-C1 build exposed a real include-order dependency: `vsf_privsock_fd_message_is_valid()` tests `message == NULL` and `control == NULL`, but the header included `errno.h` and `sys/socket.h` only. The firmware toolchain did not provide `NULL` transitively.
- Added a standalone GNU89/Werror translation unit that includes this header without prior standard includes, so missing direct dependencies are caught as a dedicated test.
- Separate 802.1x source-checker failure: C compile and ASan/UBSan runtime passed on #46321192664; only its checker used an ambiguous substring that matched a comment. Checker corrected in e434; exact-head workflow #46321407336 was queued at last observation.
- Parent #e434 Actions: 802.1x #46321407336 QUEUED; AI handoff #46321407348 QUEUED; MiniUPnP UDP #46321407325 IN_PROGRESS; select #46321407322 and NFQUEUE #46321407286 QUEUED. Earlier exact commit cc0f had NFQUEUE #46321192603, UDP #46321192541, select #46321192589, process inventory #46321192545 and AI handoff #46321192543 PASS; NVRAM #46321192567 was still running.
- Prior XY-C1 #46319862080 failure was the missing include fixed here. Require a fresh matching-source Build, Verify TRX and artifact upload before L3 PASS.
- Next: inspect this commit's vsftpd job and XY-C1 build, then continue any independent userland fix.

---

## 2026-11-29 — Correct 802.1x event-loop source-contract checker

- Parent main SHA: `cc0f0e6148e526a10b978b2819ea054b303a7b23`; this atomic commit fixes the new checker and updates handoff/log state.
- Exact workflow #46321192664 compiled production `eloop.c` with GNU89/Werror/ASan/UBSan and the runtime signal/FD regression printed PASS. Its final Python contract failed at the ordering check because the substring search matched `pselect()` in a comment, before the actual `res = pselect(...)` call.
- Narrowed the checker anchor to the actual call expression; no production-source change was needed for this failure.
- Independent known XY-C1 compile blocker: old exact-SHA #46319862080 failed at `vsf_privsock_fd_policy.h` because `NULL` was undeclared. Next fix is to include `<stddef.h>` in the policy header and re-run exact-source firmware validation.
- Parent #cc0f exact other checks: MiniUPnP NFQUEUE #46321192603 job PASS, UDP #46321192541 PASS, select bounds #46321192589 PASS. NVRAM #46321192567, Process inventory #46321192545 and AI handoff #46321192543 were still running at last observation.
- Next: validate this checker correction and fix the vsftpd public-header include blocker.

---

## 2026-11-29 — Defer 802.1x callbacks out of signal context and bound select descriptors

- Parent main SHA: `781fd47760a0de67e261eaea59cd4fe65a4d62df`; production `eloop.c`, GNU89 sanitizer fixture, dedicated workflow, source contract, handoff and log update are THIS COMMIT.
- The 802.1x `eloop_handle_signal()` previously called arbitrary user callbacks inside the POSIX signal handler. `SIGUSR1`/`SIGHUP` invoke `Handle_usr1()`, which parses configuration, allocates/frees memory, closes/reopens RADIUS sockets and frees station state. These are async-signal-unsafe operations.
- Replaced direct callback dispatch with a `sigaction()` handler that only sets a `volatile sig_atomic_t` flag. Pending callbacks are snapshotted and invoked from event-loop context. `pselect()` atomically swaps to the caller's signal mask while waiting, avoiding a lost wakeup between checking the flags and entering the wait.
- Bounded read-socket registration to `0 <= fd < FD_SETSIZE` and requires a non-NULL callback before allocation/registration, preventing invalid `FD_SET` use.
- Added GNU89/Werror ASan/UBSan coverage for descriptor bounds, invalid signals, deferred callback dispatch, and a child process delivering SIGUSR2 while the parent blocks in `pselect()`. Exact-head workflow pending.
- Parent `781fd47` exact Actions PASS: NFQUEUE #46320510093, MiniUPnP UDP #46320510006, MiniUPnP select #46320510120, event subscriber #46320510046, atomic config #46320510024, AI handoff #46320509978, process inventory #46320510285 and NVRAM #46320510023. XY-C1 #46320510005 remained at Build XY-C1 at last check; no TRX/artifact claim.
- Next: validate exact-head 802.1x event-loop regression and matching-source XY-C1 Build/TRX/artifact, then continue another cross-userland safety fix.

---

## 2026-11-29 — Bound optional MiniUPnP NFQUEUE packet parsing

- Parent main SHA: `ae823124344f565377c7edab8fd9a72211a5ad01`; NFQUEUE callback/netlink receive, IPv4/UDP policy, GNU89 regression, dedicated workflow, source contract, handoff and log update are THIS COMMIT.
- The experimental NFQUEUE callback read IPv4 protocol and UDP destination-port fields at fixed offsets before validating the captured packet size. It ignored IPv4 IHL/options, IP total length, fragment state and UDP length; short/malformed packets could cause out-of-bounds reads or invalid SSDP payload lengths.
- Added a byte-wise parser that bounds IPv4 version/IHL/total length, exact IPv4/UDP payload-length agreement, protocol, fragmentation, multicast destination, UDP header/length and destination port before exposing packet offsets. Source address/UDP source port reads now happen only after parser success.
- Changed NFQUEUE netlink receive to `recvmsg()`; drop truncated control/data messages and check `nfq_handle_packet()` failures. Invalid/short NFQUEUE packets with a valid packet header still receive the existing NF_ACCEPT verdict.
- Local GNU89/Werror ASan/UBSan fixture PASS: short-header sweep, options, IP/UDP boundaries, malformed lengths, wrong protocol/address/port, fragmentation and invalid arguments. Exact-head CI pending. Optional `ENABLE_NFQUEUE` target compilation and router runtime are not claimed.
- Parent `ae82312`: networkmap #46319861914, AI handoff #46319861888, Process inventory #46319861857 and NVRAM audit #46319861851 (including raw ioctl/kernel caller audit) PASS. XY-C1 #46319862080 reached Build XY-C1; TRX/artifact not yet started. MiniUPnP UDP regression #46319682115 PASS on ff64.
- Next: validate this exact-head NFQUEUE workflow and matching-source XY-C1 Build/TRX/artifact, then continue another cross-userland safety fix.

---

## 2026-11-29 — Reject truncated MiniUPnP UDP requests

- Parent main SHA: `faddc31b4614145db9cc12a55b3e8621078d2d4d`; NAT-PMP/PCP/SSDP source, regression, dedicated workflow, source contract, handoff and log update are THIS COMMIT.
- `ReceiveNATPMPOrPCPPacket()` previously logged `MSG_TRUNC`/`MSG_CTRUNC` but continued into ancillary parsing and returned a clipped positive payload; its fallback `recvfrom()` branch and SSDP's fixed 1,500-byte `recvfrom()` path could not reliably detect oversized datagrams. Truncated request prefixes therefore reached protocol parsers.
- Both code paths now use `recvmsg()` and reject incomplete payload/control data before NAT-PMP, PCP or SSDP parser dispatch. Validate the IPv6 `IPV6_PKTINFO` control header length before dereferencing it.
- Added GNU89/Werror ASan/UBSan tests for exact capacity, real oversized datagram `MSG_TRUNC`, real ancillary `MSG_CTRUNC`, negative syscall outcomes and invalid sizes/flags; local focused fixture PASS. Added a dedicated exact-main push/PR workflow and source/caller/path-filter assertions.
- Parent exact-head checks: vsftpd #46319038151 PASS, MiniUPnP select-boundary #46319038152 PASS, AI handoff #46319038179 PASS, Process inventory #46319038213 PASS. NVRAM audit #46319038156 remained IN_PROGRESS at raw ioctl/kernel caller review.
- XY-C1 #46318017092 SUCCESS is pinned to old SHA `1d15c3c97845f1d228d21760a14a6dfd6bd80cd9`, not this MiniUPnP source. Exact-source firmware L3 and router L4 are NOT VERIFIED.
- Next: validate this exact-head UDP workflow and matching-source XY-C1 Build/TRX/artifact; continue while the independent NVRAM audit is pending.

---

## 2026-11-29 — Retry interrupted vsftpd privilege-socket transfers

- Parent main SHA: `7efb604b50d0bc6e620c666c4b2b952b8f7f1cd5`; source, regression, source-contract and handoff update is THIS COMMIT.
- Both modern and legacy privilege-separated fd-transfer paths treated negative `sendmsg()`/`recvmsg()` as fatal. EINTR is transient for blocking one-byte transfers, so a signal could unnecessarily terminate a worker or privileged process.
- Added EINTR-only retry handling to both calls in both platform branches. Reset the receive control capacity/flags and sentinel fd before retries (or the legacy rights length and sentinel) to avoid stale ancillary state. EAGAIN and other errors remain fatal.
- Extended GNU89/Werror ASan/UBSan tests and source contracts for EINTR, EAGAIN, EIO, zero and successful returns; the source checker requires all four syscall retry loops.
- Parent `7efb604b`: vsftpd ancillary validation #46318752353 PASS, Process inventory #46318752396 PASS, MiniUPnP #46318752484 PASS, AI handoff #46318752350 PASS. NVRAM #46318752452 remained in raw ioctl audit. XY-C1 was not triggered for the vsftpd-only change; older #46318017092 remained in Build.
- Next: validate this exact-head EINTR retry slice; continue while the independent NVRAM audit is pending.

---

## 2026-11-29 — Validate vsftpd privilege-socket fd messages

- Parent main SHA: `1d15c3c97845f1d228d21760a14a6dfd6bd80cd9`; production source, regression, CI and handoff changes are THIS COMMIT.
- `vsf_sysutil_recv_fd()` accepted the first ancillary record without verifying that it was a complete `SOL_SOCKET/SCM_RIGHTS` control message for exactly one fd. It ignored `MSG_CTRUNC` and additional control headers, weakening validation at the privilege-separated process boundary.
- Added strict validation for exactly one SCM_RIGHTS descriptor, no truncation or extra headers, and the expected one-byte protocol marker. Request `MSG_CMSG_CLOEXEC` where supported so passed descriptors are not inherited across exec.
- Added GNU89/Werror ASan/UBSan tests for valid, missing, wrong-type, truncated, malformed-length and extra-header cases. Extended vsftpd push/PR filters and source-contract checks.
- No local checkout/compile is available; exact-head vsftpd test and production source contract are pending. Previous LPD #46318017105, reaper #46318017107, NVRAM #46318017160, MiniUPnP #46318017126 and handoff #46318017133 PASS on `1d15c3c`; XY-C1 #46318017092 remained at Build XY-C1 with TRX/artifact pending.
- Next: validate this exact-head vsftpd slice and same-SHA XY-C1 build artifacts.

---

## 2026-11-29 — Stop LPRng listener select busy-loop

- Parent main SHA: `76f7f36bdd7ad4fa74e86929b96d61d3543c8866`; source, policy, regression, checker and handoff update is THIS COMMIT.
- `lpd` previously ignored every negative listener `select()` result and immediately retried. Only `EINTR` is transient; errors such as `EBADF` otherwise produce an unbounded accept-loop CPU spin and leave the printer service unavailable.
- Added `lpd_select_error_should_retry()`; preserve retry on `EINTR`, capture and restore errno for all other failures, log the cause and exit nonzero. Keep the PID file for stale-instance detection: the shared PID/start-time reader recognizes the dead process, and startup's atomic pidfile rename replaces it safely.
- Added GNU89/Werror regression cases for EINTR, EBADF, EIO, zero errno, timeout and ready outcomes. Extended the process-lifecycle source contract and both push/PR workflow path filters for the new policy header.
- No local checkout/local compile is available. Exact-head LPD policy and source-contract Actions are pending.
- Previous p910nd regression #46317457799, process lifecycle #46317456627, NVRAM #46317456652, handoff docs #46317456738 and MiniUPnP #46317456600 all PASS on `76f7f36`. XY-C1 #46317456664 was still at Build XY-C1; TRX and artifact upload had not started. RAETH exact run #46317370262 PASS on `f872b3a`.
- Next: require this exact-head process-lifecycle regression PASS, then check same-SHA XY-C1 Build/TRX/artifact.

---

## 2026-11-29 — Quiesce p910nd source after hard read errors

- Parent main SHA: `f872b3a25911b9ee86dcc4af44f5fbeb01a64fe6`; this source/test/handoff update is THIS COMMIT.
- In bidirectional printing, `readBuffer()` marks a buffer `err=1` on hard read failures, but `prepBuffer()` still placed its input fd in `readfds`. A disconnected or failing printer endpoint could therefore be selected and read repeatedly while the opposite network-to-printer direction remained active, causing repeated errors/logging and a stuck return stream.
- Added `p910nd_buffer_wants_read()` to suppress read interest for invalid descriptors, hard-error buffers, EOF-latched buffers and full buffers. Transient EAGAIN/EWOULDBLOCK still remains eligible because it does not set the error flag. The network-write failure path's explicit switch to discard mode continues clearing the error flag, so printer output is drained rather than stalled.
- Added GNU89/Werror ASan/UBSan regression cases and source-checker assertions pinning policy use before `FD_SET`. Existing p910nd workflow paths cover the changes.
- No local checkout/local compile is available. Exact-head p910nd regression/source checker and XY-C1 Build/TRX/artifact verification are pending.
- On parent `4353b184`, RAETH RX target/mapped-length/NAPI-budget executables all PASS; source checker failed only because a comment anchor was backend-specific. That anchor was corrected in `f872b3a`; exact-head RAETH rerun is queued. d7 exact-head DHCP, handoff, Process, storage, NVRAM and other regression runs completed PASS; d7 XY-C1 Build remained in progress.
- Next: validate this p910nd slice on its exact SHA, then check the f872 RAETH checker rerun and same-SHA firmware artifacts.

---

## 2026-11-29 — Fix brittle RAETH NAPI source-checker anchor

- Parent main SHA: `4353b184cc2075d3ee3fd747d74e2ef56e4f0ec0`; checker and handoff correction is THIS COMMIT.
- On exact SHA `4353b184cc2075d3ee3fd747d74e2ef56e4f0ec0`, all three GNU89/Werror ASan/UBSan executables passed: GE2 RX target, mapped RX length and NAPI budget.
- The six-backend source checker then failed because it anchored the count-order assertion on a prefetch comment present in HW-LRO/RSS code but absent in normal PDMA. This was a test-contract defect, not a compile or runtime-policy failure.
- Replaced that backend-specific comment anchor with the common `raeth_alloc_skb_data()` call, retaining the ordering requirement that the budget check and DDONE readiness check happen before work is counted and before RX replacement allocation.
- The corrected exact-head source checker and XY-C1 Build/TRX/artifact verification are pending on THIS COMMIT. No local build is claimed.
- d7 exact-head DHCP select policy, AI handoff, Process inventory, DHCP lease/DECLINE/RELEASE/ARP, MiniUPnP, udhcpc, USB storage and NVRAM checks completed PASS. d7 XY-C1 #46316682052 remained in progress at Build XY-C1, with TRX and artifact steps pending.
- Next: inspect the corrected RAETH workflow on THIS exact SHA and continue a distinct stability fix while XY-C1/NVRAM checks are pending.

---

## 2026-11-29 — Enforce NAPI RX budgets across RAETH receive backends

- Parent main SHA: `d7e77f9cc6db41af16a00d26586e2eb4f99640cf`; this source/test/workflow/handoff update is THIS COMMIT.
- Six receive loops in normal PDMA, HW-LRO and RSS rings 0–3 used post-increment in `rx_processed++ > budget`. That check allows one packet beyond the NAPI budget and increments the work count before checking descriptor readiness, so an empty ring can report phantom work.
- Added shared `raeth_rx_budget_exhausted()`; stop before consuming when the assigned budget is zero or the actual processed count reaches the budget, and increment only after confirming the RX descriptor is CPU-owned. Keep the existing allocation-failure path that returns a value forcing the outer poll wrapper to stay scheduled.
- Added GNU89/Werror ASan/UBSan cases for zero/negative budgets, budget one, exact 64-packet boundary and over-boundary inputs. Extended the existing six-function checker and RAETH RX workflow to test all receive backends.
- No local checkout or local compile is available. Exact-head RAETH RX host regression/source contract and XY-C1 Build/TRX/artifact are pending on THIS COMMIT.
- Parent d7 UDHCP select #46316682066 PASS, AI handoff #46316682023 PASS; Process, DHCP lease, DECLINE/RELEASE, ARP probe, MiniUPnP and udhcpc policy runs also PASS. Parent XY-C1 #46316682052 had not started the build; NVRAM #46316682092 and USB storage #46316682068 were still running.
- Next: require the exact-head RAETH RX workflow PASS and verify same-SHA XY-C1 Build/TRX/artifact.

---

## 2026-11-29 — Stop DHCP server busy-loop after fatal select failure

- Parent main SHA: `9e3a638ebde3d79a142a6cc76e6311ca0c1b66bf`; resulting source/test/documentation change is THIS COMMIT.
- Source review found that `udhcpd_main()` retried every non-`EINTR` `select()` failure after logging only a generic message. A permanently invalid descriptor could therefore cause an unbounded busy loop and prevent the DHCP self-pipe path from servicing SIGTERM.
- Preserve the existing `EINTR` behavior, but treat other negative select results as fatal: log the underlying errno, flush lease state, set a nonzero exit result, and use the existing PID-file cleanup path.
- Extended the GNU89 policy fixture for `EBADF`, `EIO`, zero errno, `EINTR`, timeout and ready results. The source checker requires lease persistence and nonzero exit before any attempt to read the self-pipe. Existing workflow path filters cover the production source and test; XY-C1 path detection already includes `dhcpd.c`.
- No local checkout or local compile is available. Exact-head UDHCP select/source-contract and XY-C1 Build/TRX/artifact validation are pending on THIS COMMIT.
- Parent exact-head detect-link #46316178368, AI docs #46316178357, MiniUPnP #46316178388 and Process inventory #46316178387 PASS; NVRAM #46316178383 was IN_PROGRESS at last check.
- Next: require exact-head UDHCP select PASS, then inspect the XY-C1 Build/TRX/artifact steps for this source SHA.

---

## 2026-11-29 — Repair stale callback reference in LED policy regression

- Exact-head detect-link run #46316004426 on `05fe7b4d9de33a66a49eb16a5742846da36ed671` failed while compiling `detect_link_notification_policy.c`: `test_negative_front_led_write_failure_is_preserved()` still referenced the removed `count_front_led_refresh` callback.
- The new status-carrying callback had already replaced that helper in the other tests. Updated this remaining test to pass the same callback/result structure and verify the callback count stays zero when NVRAM publication fails. Four preceding policy compilations/regressions passed before this failing step.
- No production code changed in this correction. GNU89 Werror + ASan/UBSan rerun and remaining exact-head workflows pending.

---

## 2026-11-29 — Propagate Ethernet PHY LED application errors

- `update_ether_leds()` previously returned `void` and ignored both PHY driver results. The MTK/RTL switch wrappers return nonzero errno values on device-open/ioctl/close failures, but the `leds_ether` RC command could still report success.
- The function now returns the first nonzero NVRAM/PHY status, preserves its errno, and attempts both LED writes on dual-LED boards. Single-LED boards return their PHY result; no-LED boards return success. Switch initialization remains explicitly best-effort.
- The `detect_link` Ethernet callback and shared publication policy now propagate callback status to the RC dispatcher. Added positive/negative callback-result unit tests and strengthened the exact workflow source contract to verify PHY result collection/error preservation. GNU89/Werror/ASan/UBSan and exact-head Actions pending; no hardware or L3 claim.

---

## 2026-11-29 — Restore cross-session mandate after handoff validator failure

- Exact-head AI handoff documentation run #46315117485 on `b977cbde97c16fcb952bc0558544138e561138ae` failed because the live `SESSION_HANDOFF.md` had lost the required literal heading `# Cross-session execution mandate`. The failure was documentation governance, not a source or regression failure.
- Restored the required cross-session execution mandate and all required handoff sections, and refreshed the first action and validation boundary with exact SHA results: WSD XML/reflection #46315117437 PASS, WSD TCP send #46315117450 PASS, HTTP framing #46315117499 PASS, MiniUPnP #46315117449 PASS, Process inventory #46315117426 PASS, NVRAM transaction audit #46315117492 PASS. XY-C1 #46315117424 remained in progress at Build XY-C1 with TRX/artifact pending.
- This is a focused repair for a real validator failure. Exact-head AI handoff rerun pending; no firmware L3/L4 claim for the WSD source SHA.

---

## 2026-11-29 — Reject truncated WSD discovery datagrams before parsing

- `wsd_recv()` used `recvfrom()` with a fixed 9,999-byte payload capacity but could not inspect `MSG_TRUNC`. Oversized datagrams could be silently clipped and their prefix dispatched to the WSD XML/action parser as a normal message.
- The UDP branch now uses `recvmsg()`; TCP/HTTP stays unchanged. A shared policy drops `MSG_TRUNC` or over-capacity results with `EMSGSIZE` before NUL termination, without restarting the WSD listener.
- Added GNU99 `-Wall -Wextra -Werror` ASan/UBSan regression for boundary lengths, `MSG_TRUNC`, receive-error preservation, and an oversized AF_UNIX datagram observed by real `recvmsg()`. Local test PASS; exact-head CI and XY-C1 Build/TRX/artifact pending on THIS COMMIT.

---

## 2026-11-29 — Extend LED publication gate to Ethernet status

- After the front-LED publication fix passed exact-head detect-link Actions (#46314259911 on `59002f4`), the sibling `show_hide_ether_leds()` path was confirmed to have the same stale-state defect: it ignored `nvram_set_int_temp("led_ether_t", ...)` failure and still called `update_ether_leds()`, which reads the old NVRAM setting.
- Generalized the tested LED publication policy and gated both front SIGHUP refresh and Ethernet hardware update on successful NVRAM publication. Both `leds_front` and `leds_ether` RC dispatch paths now propagate publication failure.
- Source-contract assertions cover both call sequences, callbacks, header prototypes and dispatcher return paths. Exact-head GNU89/ASan/UBSan and source checks pending for this slice.

---

## 2026-11-29 — Gate front LED monitor refresh on successful NVRAM publication

- `show_hide_front_leds()` ignored `nvram_set_int_temp("led_front_t", ...)` failure and still sent SIGHUP to `detect_link`; the RC `leds_front` command also discarded the function status. This could report success while the monitor refreshed the old value.
- The function now returns the NVRAM publication status, calls the monitor refresh only after successful publication, and its RC dispatch propagates that result. The refresh remains best-effort, preserving existing behavior when publication itself succeeds.
- Extended the detect-link GNU89 regression for failed-write/no-refresh, successful-write/one-refresh, exact error preservation and missing callback. Existing detect-link Actions compile with Werror + ASan/UBSan and run the source/caller contract; exact-head result pending. No hardware or firmware L3 claim.

---

## 2026-11-29 — Fail closed when networkmap cannot publish its owned PID file

- `networkmap.c:main()` previously logged `networkmap_pid_file_publish()` failure and continued into scan initialization. That allowed an active networkmap daemon without the PID-file identity relied on by service lifecycle tooling.
- Startup now preserves the publication errno (normalizing a missing/invalid errno to EIO), logs the failure, releases socket/client resources and exits nonzero before `nmap_init()`. RC's existing detached-child readiness probe can therefore reject a child that cannot complete required lifecycle setup.
- Added GNU89-testable errno normalization, expanded the PID policy regression to verify old identity preservation and fresh identity invalidity on publish failure, and strengthened `check_networkmap_signals.py` to pin the fail-closed ordering. Existing networkmap Actions already compile/run this test with Werror + ASan/UBSan; XY-C1 paths already cover the package. Exact-head CI pending; no L3/L4 claim.

---

## 2026-11-29 — Restore mandatory handoff accuracy checkpoint and record exact-head CI

- On main SHA `8714bceb9dcb90f15a12abfcf801220ff7e2fd34`, DNSMasq lifecycle #46313145368 PASS and MiniUPnP #46313145383 PASS. DNSMasq completed its 20 substantive validation steps, including the atomic Inadyn config and daemon-start status contracts.
- AI handoff documentation #46313145361 failed because the current SESSION_HANDOFF no longer contained the mandatory end-of-session accuracy checkpoint. This documentation correction restores the required heading and exact mandatory-check / conditional-edit statement, includes all validator-required live-handoff sections, records current exact-head results, and gives the next GPT a concrete first action.
- XY-C1 #46312438205 remains tied to product-source SHA `f5a1a24c91ce636e93a547880c2c13abe054d375`; Build was still in progress at last inspection, with TRX and artifact upload pending. No L3 or L4 claim. This is one consolidated handoff/log commit; no firmware source changed.

---

## 2026-11-29 — Align SmartDNS restore checker with the shared launch helper

- DNSMasq exact-SHA run #46312909512 on `80249bd189bcc1889575eaa54f4a2f03bb79b73b` passed the SmartDNS argv regression, the lifecycle checker, and the updated count of ten startup rollback calls. It then failed on one additional stale source assertion requiring the removed direct `smartdns_Bin ... "${args:-}"` command inside `smartdns_restore_previous_instance()`.
- Production restore now calls the common `smartdns_launch_process()` helper and explicitly returns its launch failure status; the checker now pins this helper, its diagnostic/status propagation and absence of the legacy argument-string form.
- MiniUPnP regression #46312909542 and AI handoff contract #46312909593 PASS on the parent SHA. Exact DNSMasq rerun pending on THIS commit. XY-C1 production run #46312438205 remained in Build XY-C1; TRX/artifact are not yet established. No L3/L4 claim.

---

## 2026-11-29 — Correct SmartDNS lifecycle source-count contract

- Exact DNSMasq workflow #46312630984 on source checker SHA `b6a16fc66dd4c10ffc9ff1d7afc7e767500bbd9e` ran the full preceding SmartDNS/DNSMasq shell regressions successfully, then failed at `scripts/check_smartdns_dnsmasq_config.py`: a legacy assertion expected eight `smartdns_start_config_rollback()` call sites.
- The SmartDNS argv fix added two required fail-closed rollback branches—one for the primary daemon exec and one for fallback exec—so the actual startup function correctly contains ten rollback call sites. The checker is updated to require ten total and exactly two launch-status rollback calls, pinning both failure paths instead of loosening the contract.
- The prior checker delimiter correction `b6a16fc66dd4c10ffc9ff1d7afc7e767500bbd9e` passed Process inventory/lifecycle #46312630950. Exact DNSMasq/AI reruns on THIS commit are pending; XY-C1 Build for production SHA `f5a1a24c91ce636e93a547880c2c13abe054d375` was still running with TRX/artifact incomplete at last poll. No L3/L4 claim.

---

## 2026-11-29 — Pass SmartDNS coredump option as a discrete argv token

- `smartdns.sh` built the optional `-S` coredump option in a string and then quoted the whole string at each daemon launch site. Coredump-enabled launch therefore received one invalid `" -S"` argument; disabled launch appended an unnecessary empty argument. Restore, normal startup and fallback startup shared this defect.
- Centralized daemon launch in `smartdns_launch_process()`: only exact `sdns_coredump=1` adds a separate `-S` token; empty/disabled selectors add no optional argument, and malformed selectors fail closed.
- Added an exact-argv mock-daemon regression for disabled, enabled, empty and invalid-selector cases, plus source-contract and DNSMasq lifecycle workflow coverage. Exact-head DNSMasq lifecycle and XY-C1 Build/TRX/artifact are pending; hardware L4 is NOT VERIFIED.

---

## 2026-11-29 — Make the MTK TRGMII RXC scan ceiling explicit

- Source review confirmed both local RXC scan values advance by their fixed step toward the `0x68` sentinel (MT7623 step 4; MT7530 step 8). The new 32-attempt counter is defense-in-depth against future non-progressing loop changes, not a fix for a demonstrated existing infinite loop.
- Both paths now return `-ETIMEDOUT` with a distinct diagnostic if the explicit safety ceiling is ever exhausted. Existing convergence and MDIO error paths remain unchanged.
- GNU89/Werror ASan/UBSan policy and production source-order contract: exact RAETH run #46310931104 PASS. Switch ioctl/MDIO #46310931099, MiniUPnP descriptor #46310931146, NVRAM audit #46310931155 and AI handoff #46310931151 PASS on source SHA `5831010b551db91095dcfeace685385eaba08a26`. XY-C1 #46310931110 was IN_PROGRESS at last poll; Build/TRX/artifact and physical-router L4 are NOT VERIFIED.

---

## 2026-11-29 — Validate U2EC scheduler FIFO notifications

- Replaced unchecked one-byte `U2EC_FIFO` scheduler notifications with a shared checked writer using `O_NOFOLLOW`, `fstat()` and `S_ISFIFO`, EINTR-safe write and checked close. The multi-client timeout retains its one-second retry when notification fails. Production commit: `b8b4447eae27cc04c82f1cff434b690a7103fb0c`.
- Added regressions for successful FIFO event delivery, regular-file rejection without content modification, symlink rejection and invalid arguments. Updated the U2EC source checker to pin the new writer and timeout retry ordering.
- The first exact-SHA workflow found a checker assertion comparing different offsets (the `if` guard and the inner function call). Fixed the checker in `c450b1ce03a42568af1bd54e84163a2d4148892a`; exact U2EC run #46309875512 on that SHA completed PASS, including the GNU89 regression and production source-contract steps.
- XY-C1 run #46309001144 was last observed pending on earlier U2EC PID SHA `dd94ca5775088f629f8cb9b71e4b1c2193d15b45`; it predates this production source change and is not evidence for the current head. Require Build XY-C1, TRX and artifact upload PASS on the exact latest source SHA before claiming L3.

---

## 2026-11-30 — Correct iNIC startup radio sequencing and timezone cache refresh

- RT3352 iNIC startup now keeps the switch port isolated through RGMII/interface initialization. Radio-off uses the shared checked transition before `rai0` is raised; radio-on reapplies `RadioOn` and checked `TxPower` while isolated, then unisolates and publishes state. The premature MII MLME publication was moved after successful hardware startup (or the completed disabled path). Source commit: `27cf3ea6341f0891577da31a3cbaf06b63614fb7`.
- The first wireless source-contract revisions exposed stale coordinate and old-sequence assertions. They were repaired in separate atomic checker commits; exact wireless regression #46305591133 on source SHA `4a2eed7e8b4a08ea4b1ce9aa4d60a479a22e1a6c` passed, as did iNIC signal lifecycle #46305591314. Process lifecycle #46305591451 and NVRAM transaction audit #46305591389 also passed on that source SHA.
- Found that RC changed `TZ` with `setenv()` but did not refresh libc timezone state before `setkernel_tz()` called `localtime_r()`. Added `rc_timezone_env_apply()` to pair environment publication with `tzset()`, wired `setenv_tz()` to it, and added a GNU89 regression that changes POSIX TZ offsets and checks `localtime_r()`. Production/test commit: `4a2eed7e8b4a08ea4b1ce9aa4d60a479a22e1a6c`.
- The timezone C regression passed under GNU89, `-Wall -Wextra -Werror`, ASan and UBSan on the first exact run. Its companion checker initially failed because it expected the old inline `setenv()`; the checker-only correction is `5732cfff04ed2ced63d39e41504111f4ad3d096f`, and dedicated timezone run #46305723861 passed on that exact SHA. Integrated Process lifecycle #46305591451 passed on the production SHA.
- XY-C1 Build run #46305591291 is still in progress on the exact production SHA `4a2eed7e`; TRX and artifact upload were pending at last poll. Do not claim L3 until all three steps pass on that SHA.

---

## 2026-11-30 — Scope the pre-start MLME call to non-iNIC builds

- Wireless radio state run #46305076976 on `d9d9b87bd266127eceab1988bac5da4b17dbc6bf` passed its compiled policy binaries, then failed at source-contract line 748. The checker incorrectly treated the legacy `mlme_state_rt(radio_on)` call as unconditional; in `start_wifi_ap_rt()` it is enclosed by `#if !defined(USE_RT3352_MII)` and is compiled out on the RT3352 iNIC target.
- Replaced the negative substring assertion with an exact preprocessor-guard contract. No production behavior changed. Re-run wireless regression and XY-C1 validation against the resulting exact SHA; no L3 claim until Build, TRX and artifact upload all pass on one SHA.

---
## 2026-11-30 — Bound RAETH HW-LRO relinquish polling

- Both force-port and auto-learn HW-LRO setup paths spun in unbounded `while (1)` loops while `PDMA_LRO_RELINGUISH` remained asserted. A stuck ADMA engine could therefore hang the network-device open path indefinitely.
- Moved the handshake wait to the beginning of `fe_hw_lro_init()`, before secondary RX ring allocation or register publication. The new wait uses a 100 ms monotonic deadline and a 100–200 µs sleepable polling interval; timeout returns `-ETIMEDOUT` so the existing caller unwinds the primary RX ring without publishing secondary ring memory.
- Added GNU89/Werror ASan/UBSan boundary and wraparound tests plus a source contract for wait ordering, both setup modes, declaration-before-statement ordering, and XY-C1 trigger coverage. Exact-SHA CI pending; no MIPS build or hardware L4 result claimed.

---

## 2026-11-29 — Harden shared libbb packet-info ancillary parsing

- Main at checkpoint: `11c20af2244f0f18465de5103f09511352da84d0`; packet-info hardening source SHA: `11c20af2244f0f18465de5103f09511352da84d0`.
- `recv_from_to()` now zero-initializes its ancillary union, validates recognized IPv4/IPv6 cmsg payload lengths and offsets against the returned `msg_controllen` before copying address/scope fields, and rejects `MSG_CTRUNC` before walking control records. `MSG_TRUNC` remains a distinct payload condition.
- Added a GNU89 host regression covering valid v4/v6 payloads, short cmsgs, returned-length overruns, invalid offsets, oversized cmsg lengths, and ancillary truncation. Both DHCPv6 and XY-C1 workflows compile it with `-Wall -Wextra -Werror` and sanitizers.
- The initial fixture revision was caught by exact-SHA Actions: one offset fixture incorrectly fit in CMSG padding and another had an unused local under `-Werror`. Follow-up atomic test-only commits corrected both; the exact-SHA DHCP workflow passed on `18aab817b5347f0764938a85c1efcb159492044e`. The later `MSG_CTRUNC` source delta still requires its own exact-SHA workflow verification: DHCP=completed/success (run 46303273778); XY-C1=in_progress/pending; Build XY-C1=in_progress/pending; Verify TRX output=pending/pending; Run actions/upload-artifact@cf430e030ddbb5b0abf93d22962f4752f3646cd9=pending/pending; Report host-only validation=pending/pending.
- Prior L3 evidence remains only `4fa575df46523ec0ca94e32df5b62a96a1423df1` (Build XY-C1, TRX and artifact upload PASS); no L4 hardware evidence.
- Next: verify exact-SHA Actions for `11c20af2244f0f18465de5103f09511352da84d0`, especially real XY-C1 Build/TRX/artifact, then continue the next independent repository stability/security fix.

---

## 2026-11-30 — Restore AI handoff roadmap size headroom

- AI handoff documentation run #46301226107 on SHA `746a3978d90982f308fe18527bbccca806746159` failed because `REFACTOR_ROADMAP.md` was 131,599 bytes, 527 bytes over its 128 KiB hard limit. The live dashboard's superseded post-matrix 2022/23 checkpoints were removed; current module status, priority queue, working rules and verification matrix remain. Existing hash-indexed roadmap history was not modified.
- The separate HTTPD checker failure on product SHA `d2c620c00c5c1febe6bba5b470b2ada9f6c91960` was corrected by commit `3409133d7faad6f5c3c7e984fe69eaa6d8df8068`; HTTPD auth/security #46301479544 PASS. Networkmap regression #46301226138, Process #46301226064 and MiniUPnP #46301226134 PASS on SHA `746a3978`.
- Current XY-C1 build #46301346243 (product SHA `d2c620c0`) and NVRAM audit #46301346289 remained in progress; TRX/artifact not yet complete. Exact-head AI docs rerun pending; no L3 or L4 claim.

---

## 2026-11-30 — Send complete HTTP requests from networkmap discovery probes

- `http_query()` used a 14-byte buffer for the full `GET / HTTP/1.1\r\nHost: ...` request. The 14-character request line alone was truncated by `snprintf()`, so the function sent an incomplete HTTP request and could miss otherwise healthy HTTP services.
- Added a bounded formatter that rejects invalid inputs and truncated output before any socket write; the probe now uses a 128-byte buffer and sends only the formatter's verified complete length.
- Extended the GNU89/Werror ASan/UBSan HTTP policy regression for complete request bytes, short-buffer rejection/no partial output, and invalid arguments. Exact-head networkmap Actions and XY-C1 Build/TRX/artifact are pending; no MIPS runtime or hardware L4 claim.

---

## 2026-11-29 — Complete remaining MBIM/QMI source-checker marker repair

- Parent main SHA: `a64596bdf0ffd5a9ea3c32d875c5beec75565a29`.
- USB modem exact-SHA run #46298763266 on `6cc074d3` compiled and ran the MBIM fail-closed policy regression and all preceding modem/QMI fixtures, then failed only in the final QMI source checker. Two separate QMI body-boundary markers still searched for the old `const char*` spelling of the MBIM signature.
- Updated both remaining source-checker markers to match `const char *control_node`; no production behavior or test logic changed.
- On intervening exact SHA `a64596b`, AI docs #46299027320 and HTTPD select descriptor #46299027339 PASS. Process inventory #46299027303, NVRAM #46299027549, HTTPD auth #46299027420 and XY-C1 #46299027294 were still running. No current L3/L4 claim.
- Next: require exact-SHA USB modem identity and AI docs PASS; poll pending audits and verify Build/TRX/artifact separately.

---

## 2026-11-29 — Fail closed for unsupported MBIM NDIS control

- Parent main SHA: `33660ad54d2dcaa1a9521116808c3fc964973569`.
- Source review found the `cdc_mbim` branch inside the “matching WDM node exists” block and left `control_required=0`. The backend stub returned 1 for “not supported”; because optional control failures are ignored, the caller could proceed to start WAN DHCP without establishing an MBIM packet-data session. Missing WDM nodes also fell through to the optional path.
- Moved MBIM detection ahead of the optional-control fallback and mark it mandatory. Missing matching WDM control node now returns `ENODEV`; an available node still returns `EOPNOTSUPP` until the MBIM backend is implemented. Both failures stop dependent DHCP startup.
- Added a GNU89 regression for both missing-node and unsupported-backend statuses and extended the USB modem workflow source contract to require the MBIM mandatory-control flag and explicit errno returns. No MBIM implementation or unsupported feature claim is added.
- Parent SHA `33660ad`: LPRng regression #46298114330, Process lifecycle inventory #46298114470 and NVRAM transaction audit #46298114413 PASS. XY-C1 #46298114500 remained in Build XY-C1; TRX/artifact pending. No L3/L4 claim.
- Next: exact-SHA USB modem identity and AI handoff workflows must PASS; separately confirm Build/TRX/artifact on the current firmware SHA.

---

## 2026-11-29 — Fail closed for unsupported MTK iNIC switch controls

- Parent main SHA: `2943c9000e19aaae627367b50b462e8c5d2d5385`.
- `switch_mtk_esw.c` implemented `phy_isolate_inic()` and `phy_disable_inic()` as N.A. no-op stubs returning zero. When the optional RT3352 MII iNIC control path is combined with the MTK switch backend, `net_wifi.c` interprets zero as successful isolation/RGMII control even though no switch ioctl ran.
- Added a shared unsupported-capability policy returning positive `EOPNOTSUPP` and setting `errno`, matching the MTK backend's positive-errno return convention. Both stubs now fail explicitly; RTL8367 ioctl operations are unchanged.
- Added a GNU89/Werror ASan/UBSan fixture, source assertions that both stubs call the helper and cannot return success, and exact push/PR path triggers in the iNIC regression workflow.
- Local fixture result: PASS. No full RC/MIPS firmware build or hardware test is claimed. The combined board configuration was not found in the scanned shipped board configuration files, so record this as defensive backend correctness, not a verified deployed-board incident.
- Exact-SHA host workflow and AI handoff validation are pending on the new commit. XY-C1 production-input run #46296756687 for source SHA `ac9e0771` remained in progress at last poll (Build active; TRX/artifact pending).
- Next: verify exact SHA iNIC/AI workflows, finish the existing XY-C1 run, then continue an independent userland stability/security fix.

---

## 2026-11-29 — Restore the validator-required active-task handoff section

- Parent main SHA: `f97916cbab8735dd4ddaa11f849ac68874184449`.
- Exact-SHA AI handoff docs #46297371689 failed because `SESSION_HANDOFF.md` renamed the required `## Active task` section to `## Active engineering context`. The immediately preceding correction had already restored the required `Before context exhaustion` rule; the validator stopped at the next required heading.
- Restored the canonical `## Active task` heading and refreshed the handoff's exact-SHA state: wireless #46297223924 and MiniUPnP #46297371714 PASS; XY-C1 #46297223944 completed host-only with Build, TRX and artifact steps skipped, so it is not L3 evidence.
- This is a governance/validator correction only; no product source or runtime behavior changed. The exact-head AI handoff workflow must pass before the documentation task is closed.
- Next: verify that exact-head handoff check, then continue an independent cross-userland stability/security source fix.

---

## 2026-11-29 — Restore the required pre-context-exhaustion handoff rule

- Parent main SHA: `1f9c2e5b79069c2eb6762e3dccac46de60bbee15`.
- Exact SHA `1f9c2e5b` wireless-radio state regression #46297223924 PASS and MiniUPnP descriptor-bounds #46297223925 PASS. AI handoff docs #46297223931 failed because the concurrent handoff rewrite omitted the validator-required literal `Before context exhaustion`; the new cross-session intro now states the exact rule.
- The same SHA wireless teardown checker passed after replacing the obsolete explicit-`else` lookup with the semantic force-disable-path marker. XY-C1 run #46297223944 remained in progress; Build/TRX/artifact results not yet established.
- This is a documentation-contract correction only; no production behavior changed. The next AI handoff workflow must pass on its exact SHA.

---

## 2026-11-29 — Align wireless iNIC teardown contract with the actual fall-through disable path

- Parent main SHA: `b91615a87e04f2cf56a8127fe0e67f318fdb53df`.
- Exact SHA `b91615a8` wireless-radio run #46297083195 failed after all GNU89 radio, config-publication, region, bridge and guest-isolation fixtures passed. The inline source checker still required an explicit `} else {` for `start_inic_mii()`, but the function intentionally returns from the `inic_enabled` branch and then falls through to the force-disable path.
- Replaced the brittle `rfind("} else {")` lookup with the existing semantic marker for the force-disable block. The regression still checks that interface-down status is accumulated before bridge removal, switch isolation, RGMII disable and reset assertion; no production code changed.
- Exact parent-SHA iNIC signal lifecycle #46297083259 and AI handoff docs #46297083181 PASS. XY-C1 #46297083188 remained at checkout/build; Build, TRX and artifact upload had not completed at last poll.
- Next: require wireless-radio and AI handoff workflows to PASS on the new exact SHA; continue independent source work while XY-C1 is pending.

---

## 2026-11-30 03:25 CST (UTC+8) — Repair the remaining wireless radio source-contract expectation

- Parent main SHA: `1168028e31824b50c5ba11ea3ede3e3cc30920a4`.
- iNIC signal #46296917128 and AI documentation #46296917086 PASS on exact SHA `1168028e`.
- Wireless radio #46296917083 compiled and ran the radio policy binary plus Ralink configuration, region, bridge and guest-isolation tests, then raised `ValueError: substring not found`: the inline checker still demanded the deleted direct RadioOn command in its ordered startup-effects tuple. Replaced that obsolete token with the shared `wireless_inic_radio_disable_hardware()` call.
- No production source or test behavior changed in this validation-only correction. XY-C1 #46296917091 remained in checkout/ccache/build at last poll; no L3 claim.
- Next: require Wireless radio state and AI docs to PASS on the correction SHA; inspect Build/TRX/artifact on #46296917091 individually.

---

## 2026-11-30 03:18 CST (UTC+8) — Align iNIC source contracts with the shared radio-off helper

- Parent main SHA: `ac9e077136dd43476554e99bda6514a0e613b855`.
- Exact-SHA wireless-radio #46296756709 compiled and ran the GNU89 radio policy, Ralink config, region, bridge and guest-isolation tests, then failed because its inline source contract still expected the removed direct `doSystem(...RadioOn=0)` call. Replaced that stale assertion with checks for the shared disable helper, NVRAM-independent startup context and isolation-before-interface-up ordering.
- Exact-SHA iNIC signal #46296756683 compiled and ran signal deferral, guest schedule, daemon readiness and lifecycle-lock fixtures; its source checker failed only because its whitespace-normalized token did not account for the space after the helper's opening parenthesis. The checker now matches helper and callback arguments separately.
- AI handoff docs #46296756692 PASS on `ac9e077`. Firmware #46296756687 was still in ccache/build setup at last poll. No L3/L4 claim.
- Next: require both corrected source contracts and AI docs to PASS on the new exact SHA, and check XY-C1 Build/TRX/artifact separately.

---

## 2026-11-30 03:02 CST (UTC+8) — Isolate RT3352 iNIC before radio-off interface startup

- Parent main SHA: `c7dca7f3bb6a3ee8b1ca311ad53b1cf8a1c0e74f`.
- Source review found the MII startup path enabled RGMII, brought `rai0` up and configured iNIC before issuing `RadioOn=0`; the radio-off branch omitted switch isolation. That contradicted the existing runtime/health-check isolation boundary and left an exposure window with the disabled radio still attached to the LAN switch path.
- Added `wireless_inic_radio_disable_hardware()`, shared by runtime radio transitions and startup. It always attempts switch isolation then MLME power-off and preserves isolation failure as primary.
- The radio-off boot path now invokes the helper immediately after RGMII enable and before `wif_control_success(rai0, 1)`; failure runs the existing fail-safe teardown. The later unsafe direct `RadioOn=0` operation is removed.
- GNU89 policy tests cover successful disable, power-off failure and isolation failure while still attempting power-off. The iNIC source checker pins helper-before-interface-up ordering and rejects reintroduction of the direct unisolated command.
- Parent exact-SHA DHCPv6 IA #46295958379, udhcpc status #46295958302, AI docs #46295958350 and MiniUPnP #46295958320 all PASS on `c7dca7f3`. XY-C1 #46295599086 for older source `79a7d909` was still compiling Build XY-C1 at last poll; TRX/artifact were not reached. No L3/L4 claim.
- Next: require exact-SHA wireless-radio policy, iNIC source contract and AI docs PASS; check old XY-C1 terminal result separately.

---

## 2026-11-30 02:34 CST (UTC+8) — Repair UDHCP select-fd checker function extraction

- Parent main SHA: `79a7d9095674626ff64cde348f94b90085566a7a`.
- Exact-SHA DHCPv6 IA #46295599111 on `79a7d909` compiled and ran every GNU89/Werror ASan/UBSan policy fixture, then the source checker raised `ValueError: substring not found`: a short token with `rindex` selected a later helper call rather than the function definition.
- Exact-SHA udhcpc script #46295599075 also compiled and ran its policy fixture, then its checker selected the `client6_mainloop()` forward declaration instead of the definition and failed to find a body. Neither failure was a production C or policy assertion failure.
- The DHCPv6 checker now identifies the full `static inline int` helper definition; the udhcpc checker anchors the main-loop definition with its newline/open brace. No runtime code or test semantics changed.
- Exact SHA `79a7d909` PASS: DHCP server ARP allocation #46295599149, DHCP server DECLINE/RELEASE #46295599076, signal overflow #46295599088, select interruption #46295599067, DHCPv6 wait timestamp #46295599077, DHCPv6 Reply retry #46295599071, MiniUPnP #46295599085, WAN DHCP #46295599081, process regression #46295599078, process inventory #46295599073, USB storage #46295599089 and AI docs #46295599070. DHCPv6 IA and udhcpc source checkers failed as stated. XY-C1 #46295599086 remained in Build; NVRAM #46295599103 was running. No L3/L4 claim.
- Next: require exact-SHA DHCPv6 IA + udhcpc contracts to PASS; inspect XY-C1 Build/TRX/artifact and NVRAM terminal status.

---

## 2026-11-30 01:50 CST (UTC+8) — Guard UDHCP fixed-size select fd_set boundaries

- Parent main SHA: `e6037489db2018d0e87f006ad697621d3697ca2e`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- DHCP relay XID compile failure #46295317548 on `748aa809` was a missing `<stdint.h>` include in the new standalone policy header and test fixture. The correction is in parent `e6037489`; exact-head XID run #46295490044 is now the recheck. The parent SHA's relay select descriptor #46295317686, giaddr/hop-limit #46295317499, MiniUPnP #46295317366, relay response destination #46295317413, relay select-error #46295317424 and AI handoff #46295317368 all passed.
- Found another memory-safety gap: shared `udhcp_sp_fd_set()` unconditionally used `FD_SET` for the signal pipe and extra socket, while `udhcp_sp_read()` used `FD_ISSET` without checking `FD_SETSIZE`. DHCPC, DHCPv6 udhcpc, and DHCP server consume the helper. Production `dhcp6c` has an independent direct `FD_SET(csock)`.
- Added a common fd-range policy and bounds checks before all these macros. Invalid descriptors now return `EOVERFLOW` before touching `fd_set`; D4/D6 clients retain their existing active-lease deconfigure/retry handling, DHCP server exits nonzero safely, and production DHCPv6 reuses its IA-drain fatal-select path.
- Added GNU89 regression coverage for negative, boundary, and over-boundary descriptors plus both signal/extra fd combinations. Added source-contract checks and symmetric push/pull filters for the DHCP workflows, and the XY-C1 path filter for the new policy header.
- No local checkout or local compile is available; all validation must come from exact-SHA Actions. The XY-C1 firmware validation run #46295490045 on parent `e6037489` was pending at the time this slice was prepared; no Build/TRX/artifact or hardware L4 result is claimed.
- Next: inspect exact-SHA udhcpc, DHCPv6 IA, and XY-C1 workflows for this commit; repair any genuine failure before moving to another independent stability issue.

---

## 2026-11-30 01:40 CST (UTC+8) — Fix DHCP relay XID fixture missing stdint declarations

- Parent main SHA: `748aa8096105b3c7771241aa0d07ba90983fa28b`.
- Exact-SHA relay XID workflow #46295317548 failed at the GNU89/Werror compile step before executing tests: the newly introduced `udhcp_relay_xid_policy.h` and fixture used `uint32_t`/`uint8_t` without including `<stdint.h>`. The error is a header self-containment/fixture include defect, not a policy assertion failure.
- Added explicit `<stdint.h>` includes to both the reusable policy header and standalone host fixture. The source checker now requires both includes to prevent recurrence.
- No existing production relay logic or XID matching expectations changed. Re-run the focused exact-head XID workflow after this correction.
- The same parent SHA `748aa809` DHCP relay select bounds #46295317686, giaddr/hop limit #46295317499, MiniUPnP #46295317366, AI handoff #46295317368, relay response destination #46295317413 and select-error #46295317424 PASS; XY-C1 and unrelated USB/NVRAM/process audits were still running at last poll.
- Next: require the XID regression to compile and pass, then resume the staged UDHCP FD_SETSIZE safety slice using the then-live main tree (the initial prepared commit lost its expected-SHA lease to an independent main update and was not promoted).

---

## 2026-11-30 03:10 CST (UTC+8) — Reject ambiguous DHCP relay reply keys across client interfaces

- Parent main SHA: `81744678a36c3a43fe35fb4a1c9da22ffe61688e`.
- Source review found that `xid_add()` keyed retransmissions by client-interface index, but `xid_find()` intentionally matched only fields echoed by the DHCP server: XID, giaddr, hardware type/length and chaddr. When two client-side sockets supplied the same wire-visible key (possible when logical client paths share a giaddr), both entries were admitted and a server reply could be delivered to whichever entry appeared first in the linked list.
- Added a shared full reply-key comparison and an ambiguity policy. `xid_add()` now rejects a matching pending wire key from a different client interface, preserves same-interface retransmission refresh, and reports ambiguity separately from the bounded-table-full case. `xid_find()` uses the same complete key comparator.
- Extended the GNU89 XID fixture for same/different interface, XID, giaddr, htype, hlen, chaddr and null-key cases; strengthened the source checker. Existing DHCP relay XID workflow and XY-C1 path filters already cover the touched production policy/source and regression fixture.
- No full repository checkout or local firmware build is available. Exact-SHA DHCP relay XID / source-check, AI docs and XY-C1 Build/TRX/artifact statuses must be verified in Actions after this commit.
- Prior exact-SHA AI docs and MiniUPnP runs #46294825902 and #46294826009 PASS on parent `81744678`. Production firmware run #46294389881 on `53e85352` was still at Build with TRX/artifact pending at last observation; no L3 or hardware L4 claim.
- Next: inspect Actions on the resulting main SHA, fix any true failure, then continue an independent stability/security slice.

---

## 2026-11-30 02:43 CST (UTC+8) — Restore mandatory handoff checkpoint contract

- Parent main SHA: `cbcd9603b9454636d3267fc7886da374da4b98eb`.
- The exact-SHA AI documentation workflow #46294638527 on `cbcd9603` passed the prior roadmap size gate but failed because the revised handoff lacked the validator-required mandatory checkpoint contract and current repository/active task/verification/next-action section headings.
- Restored the handoff's cross-session execution mandate, mandatory-but-conditional-write checkpoint, anti-churn guard, exact first-action section and verification boundary. No production source, workflow trigger or test expectation changed.
- Exact-SHA MiniUPnP regression #46294638497 PASS on `cbcd9603`. Production source SHA `53e85352` focused DHCPv6, WAN DHCP, MiniUPnP, both process checks, USB storage and NVRAM workflows PASS; XY-C1 #46294389881 was still in Build with TRX/artifact pending at last observation. No L3 claim.
- Next: require the AI handoff documentation contract to PASS on this correction SHA; separately check the final XY-C1 Build/TRX/artifact outcome for production SHA `53e85352`.

---

## 2026-11-30 02:27 CST (UTC+8) — Restore the roadmap hard-size gate after DHCPv6 packet-info

- Parent main SHA: `53e853521113cf455b379fdd7e993a278315422f`.
- Exact-head AI handoff run #46294389919 failed at the documentation validator because `REFACTOR_ROADMAP.md` measured 131078 bytes against the 131072-byte hard limit. The failure was not a source or test failure.
- Removed the stale tail phrase “and continue the stability ledger outside RAETH” from the completed 2026-11-23 RAETH checkpoint. The engineering status and remaining exact-head verification instruction are preserved; the updated roadmap is 131030 UTF-8 bytes.
- Exact-SHA DHCPv6 IA publication / required packet-info #46294389901 PASS; WAN DHCP callback #46294389879, MiniUPnP #46294389918 and Process lifecycle inventory #46294389969 PASS on the parent SHA. XY-C1 #46294389881, USB storage #46294389972, Process umbrella #46294389895 and NVRAM audit #46294389876 were IN_PROGRESS at last observation. No L3 claim.
- This is a documentation-contract correction only; no source behavior or test expectations changed. Next: require the AI handoff workflow to PASS on this correction SHA, and verify the terminal XY-C1 Build/TRX/artifact result for production SHA `53e853521113cf455b379fdd7e993a278315422f`.

---

## 2026-11-30 02:15 CST (UTC+8) — Require DHCPv6 packet-info ancillary data before socket startup

- Parent main SHA: `ddd4eff1d77ae44e74addf2e608e6c92c21ccb72`.
- Source review found `sock6_init()` called BusyBox's optional `socket_want_pktinfo()`, which deliberately ignores `setsockopt()` failures. The DHCPv6 receive path later requires `IPV6_PKTINFO` ancillary data to populate `sin6_scope_id` and rejects packets whose interface index is missing or mismatched. If packet-info setup failed, the daemon could start and then silently discard every valid Reply until the acquisition timer expired.
- Added a DHCPv6-specific checked option policy: try `IPV6_RECVPKTINFO` first, then `IPV6_2292PKTINFO` only when the compiled receive parser supports it; preserve caller errno on success and fail startup with the final socket-option error when neither option works. Generic optional libbb behavior remains unchanged.
- Added a GNU89/Werror ASan/UBSan fault-injection fixture for primary success, legacy fallback, both-option failure, compile-time unavailability, duplicate option avoidance, errno-less failure and missing setter. Extended DHCPv6 source contracts and push/PR filters; added the production header to XY-C1 path triggers.
- Local fixture command: GNU89/Werror + ASan/UBSan; result PASS. No full checkout, local firmware build, or hardware test is claimed.
- Parent exact SHA `ddd4eff1`: AI handoff, udhcpc source-filter and MiniUPnP runs #46294140199, #46294140277 and #46294140204 were IN_PROGRESS at last poll. The prior parent `680ab902` udhcpc run #46293996417 failed because its `pull_request` workflow filter omitted the two new DHCPv4 send-path files; the follow-up `ddd4eff1` adds both paths and starts a fresh exact-SHA run.
- This commit's DHCPv6 IA regression and XY-C1 Build/TRX/artifact are pending. Hardware DHCPv6 interoperability remains NOT VERIFIED.
- Next: poll exact-SHA DHCPv6 IA and XY-C1; fix any failures. Then continue the DHCPv4 server/relay socket scoping review without waiting on pending firmware work.

---

## 2026-11-29 22:40 CST — Keep udhcpc push and pull-request trigger paths symmetric

- Parent main SHA: `680ab902ccded4df34b9a30b045497175a91d9fb`.
- The interface-bound DHCPv4 unicast sender commit added `packet.c` and `udhcp_socket_policy.h` to the workflow push filter, but the pull-request filter remained unchanged because the first insertion matched only the push block. The source checker enforces exact push/PR filter parity.
- Added both paths under the pull-request filter. No source logic or regression expectations changed.
- Parent exact-head DHCPv4 workflow #46293996417 was still running when this repair was prepared; this follow-up will trigger a fresh exact-SHA source/test run.
- Next: verify the GNU89/Werror ASan/UBSan test and Python source checker; inspect XY-C1 Build/TRX/artifact for each exact head separately.

---

## 2026-11-29 22:35 CST — Bind DHCPv4 unicast renew/release sockets to the lease interface

- Parent main SHA: `61da802fb94bd932fe3e658305dcf6887aa716f2`.
- Exact-SHA CI for parent `61da802f`: DHCPv6 IA publication/delegated-prefix #46292710177 PASS; DHCPv6 script retry #46292710128 PASS; process lifecycle #46292710069 PASS; AI handoff contract #46292710167 PASS; MiniUPnP #46292709935 PASS; NVRAM boundary #46292709994 PASS; WAN DHCP callback #46292710011 PASS; USB hotplug #46292710055 PASS. XY-C1 #46292710042 was still in the Build XY-C1 step at the last poll; TRX/artifact upload not yet verified.
- Source review found that DHCPv4 broadcast/rebind packets use an AF_PACKET socket bound to `client_config.ifindex`, and the receive socket is bound to the configured device, but T1 unicast renewals and DHCPRELEASE use a separate PF_INET UDP socket bound only to the lease source IP. On multi-WAN/multi-route configurations the kernel can select a different egress interface for this independent socket.
- Added an interface-bound UDP send variant for DHCP client unicast traffic. It applies `SO_BINDTODEVICE` before source bind/connect/write, using the same alias-to-base-device normalization as the listener (`eth0:1` -> `eth0`; VLAN names remain unchanged). The existing generic API remains deliberately unbound for DHCP server relay forwarding, where the route to a remote relay must remain kernel-selected.
- Added GNU89 host regression coverage for alias normalization, invalid/empty names, and output buffer bounds; extended the source contract to check binding precedes bind/connect and verifies relay callers keep the generic API. Updated BusyBox udhcpc and XY-C1 workflow path filters.
- Resulting commit: THIS COMMIT. Exact-SHA GNU89/Werror ASan/UBSan policy/source check and XY-C1 Build/TRX/artifact still need verification. No local checkout or hardware test is claimed.
- Next: verify exact-SHA policy/source contract and firmware build. Then inspect DHCP daemon send paths and multi-WAN interface scoping, while the firmware workflow is pending.

---

## 2026-11-30 02:37 CST (UTC+8) — Fail closed when production DHCPv6 socket cannot bind to WAN interface

- Parent main SHA: `61158f9b0426eeee5532ba5d8133b7e1f11be877`.
- Exact SHA `61158f9b` DHCPv6 IA publication/delegated-prefix tests + source contract #46292471899 PASS; AI handoff contract #46292471910 PASS; MiniUPnP descriptor regression #46292471956 PASS.
- Source review of the production `dhcp6c` startup found `setsockopt_bindtodevice(csock, ifname)` returned an error status but the caller ignored it and continued to publish the PID/start DHCPv6. BusyBox's helper returns `-1` when `SO_BINDTODEVICE` is unsupported or the kernel rejects binding. A wildcard DHCPv6 socket could therefore listen/send beyond the configured WAN interface, risking cross-WAN leakage and incorrect routing for global-unicast servers.
- Startup now aborts before PID publication or DHCP exchange if the socket cannot be bound to the selected interface. The helper's own errno diagnostic remains; no silent fallback to an unbound socket. Extended the DHCPv6 IA source contract to lock in the required order.
- Resulting commit: THIS COMMIT. Exact-SHA DHCPv6 IA source/test workflow and XY-C1 validation should be checked independently.
- XY-C1 workflow #46292381208 on parent `75b4c8a4` had passed all pre-build source/policy stages and was still compiling XY-C1; TRX and artifact upload remained pending at the last poll.
- Next: verify the exact source contract, then inspect DHCPv6/DHCPv4 socket binding and send-path constraints across userland without widening unrelated changes.

---

## 2026-11-30 02:24 CST (UTC+8) — Normalize DHCP6C select-shutdown source assertion

- Parent main SHA: `75b4c8a464eff8604ca8fba6ff338d182fece541`.
- Exact SHA `75b4c8a4` DHCPv6 IA publication workflow #46292381277 compiled and ran all GNU89/Werror ASan/UBSan regression binaries successfully. The source-contract phase failed only because the new checker expected `int cleanup_started = ...` on one physical line, while the valid C declaration intentionally wraps after the equals sign.
- Normalize whitespace in the extracted main-loop body and keep the same exact declaration contract. No C source or policy test was changed and no production behavior was loosened.
- Resulting commit: THIS COMMIT. Recheck exact-SHA DHCPv6 IA source contract and XY-C1 Build/TRX/artifact.
- Next: after the IA workflow is green, continue independent stability fixes while the firmware workflow runs.

---

## 2026-11-30 02:18 CST (UTC+8) — Keep production dhcp6c IA cleanup alive after fatal select failure

- Parent main SHA: `ac99a1d4e676803e39b36b3ba6569443a3b32968`.
- Exact SHA `ac99a1d4` Actions confirmed PASS: DHCPv4/experimental udhcpc script-status #46291880821, DHCPv6 wait timestamp #46291880784, MiniUPnP #46291880835, USB hotplug #46291880766, process lifecycle inventory #46291880801, and AI handoff contract #46291880855. XY-C1 firmware validation #46291880760 and NVRAM transaction audit #46291880892 were still in progress at the last poll; no L3 build/TRX/artifact result is claimed.
- A separate review found the production WIDE-derived `dhcp6c` event loop still treated any non-EINTR `select()` error as immediate process death. That bypassed its existing SIGTERM/SIGHUP shutdown path, which releases IA_NA/IA_PD and retries kernel address/prefix deletion. This could orphan configured IPv6 addresses or delegated-prefix subnets.
- Fatal select errors now transition once to the existing shutdown/drain state, without duplicating cleanup if SIGTERM/SIGHUP already started it. The loop switches to timer-only waiting (zero-fd `select`, with a one-second sleep fallback) so DHCP Release expiry and local kernel cleanup retry timers continue despite the broken socket. It exits nonzero only after the existing shutdown-ready gate confirms no pending IA cleanup or Release events. EINTR remains a normal wakeup.
- Added pure policy tests distinguishing EINTR from a fatal select error and extended the DHCPv6 IA source contract for cleanup ordering, timer fallback, no duplicate shutdown, and nonzero exit.
- Resulting commit: THIS COMMIT. Run the exact-SHA DHCPv6 IA publication and XY-C1 validation workflows; no local checkout test is claimed.
- Next: fix any exact-SHA contract/build failures. Then continue through DHCP/IPv6 lease-expiry and prefix-cleanup lifecycle gaps; confirm XY-C1 Build, TRX and artifact separately before any L3 claim.

---

## 2026-11-30 02:03 CST (UTC+8) — Fail closed on fatal select errors in DHCPv6 client

- Parent main SHA: `a09a3e7cd901c2d40fc8a69400692b120f1e6f4a`.
- DHCPv4 slice is now green on exact SHA `a09a3e7c`: BusyBox udhcpc GNU89/Werror ASan/UBSan + source contract #46291572380 PASS; MiniUPnP #46291572372 PASS; AI handoff contract #46291572381 PASS.
- Independent source review found the same lifecycle defect in BusyBox's experimental DHCPv6 `udhcpc6` applet: a non-EINTR `select()` failure called `bb_perror_msg_and_die()` even when BOUND/RENEWING/REBINDING had already committed an IPv6 lease. The DHCPv6 client already had retryable deconfig handling, but the fatal path bypassed it.
- The fatal path now returns failure, preserves `-R` DHCPRELEASE behavior, immediately invokes deconfig when an active lease exists, and enters the existing retry loop if cleanup fails. Errors without an active lease exit nonzero without deconfiguring an unrelated interface. Source checker now asserts the state gates and cleanup ordering; the shared policy test already exercises the active/no-active decision.
- `UDHCPC6` is marked default-off / not production-ready in BusyBox config comments. Treat this as source-hardening; the DHCPv4 and DHCPv6 source-contract workflow is the intended validation. Firmware build triggering for this dormant applet is not assumed.
- Resulting commit: THIS COMMIT. Exact-head GNU89/Werror ASan/UBSan and source checks pending. No local checkout test is claimed.
- Next: confirm exact-head policy/source checks pass, then continue the next active DHCP/network reliability defect. XY-C1 and hardware L4 remain separately unverified.

---

## 2026-11-30 01:50 CST (UTC+8) — Fix source-checker normalization order for DHCPv4 select cleanup

- Parent main SHA: `44992a5f2c6c4e7b65510f7bb68254c65a9408f6`.
- Exact SHA `44992a5f` udhcpc run #46291397239 compiled and ran the GNU89/Werror ASan/UBSan regression suite successfully. The checker then failed at line 938 with a Python `NameError`: the new cleanup-guard assertion referenced `exit_compact` before that variable is assigned later in the checker.
- Replaced the premature variable reference with inline whitespace normalization of the already-extracted exit-cleanup block. The assertion still requires the exact three-term cleanup gate; no source or test behavior was relaxed.
- Resulting commit: THIS COMMIT. Re-run exact-head udhcpc workflow and keep XY-C1 Build/TRX/artifact status separate; local checkout is unavailable, so no local test is claimed.
- Next: once DHCPv4 checker is green, apply the same fatal-select cleanup audit to the DHCPv6 client, which has an analogous direct fatal `select()` exit while a lease may be active.

---

## 2026-11-30 01:48 CST (UTC+8) — Align udhcpc exit-cleanup checker with fatal-select deconfiguration

- Parent main SHA: `f0cb754ca419ff4eaaa15fad551d314ce6c75420`.
- Exact SHA BusyBox udhcpc workflow #46291225203 compiled the GNU89/Werror ASan/UBSan policy test successfully; the source-contract step then failed at line 937 because its old assertion expected the exact two-term `-R || DECONFIG_PENDING` guard. The source now intentionally adds `select_error_cleanup_required` so a fatal select failure with an active lease also enters the existing retry-until-cleanup exit path.
- Updated the checker to require the three-term guard while retaining the existing `-R` release and retry ordering assertions. No production code or test expectations were relaxed.
- Exact parent SHA `f0cb754c`: WAN DHCP callback #46291225194 and DHCPv6 script retry #46291225171 PASS; XY-C1 #46291225184, NVRAM #46291225168, Process fail-closed #46291225250 and USB hotplug #46291225220 were IN_PROGRESS at last poll.
- Resulting commit: THIS COMMIT. The exact-head udhcpc policy/source-checker and XY-C1 Build/TRX/artifact workflows must be rechecked; no local checkout test is claimed.
- Next: confirm the exact-head checker passes, repair any further source-contract failure, then continue independent DHCP lifecycle work while firmware Actions run.

---

## 2026-11-30 01:37 CST (UTC+8) — Deconfigure an active DHCP lease when daemon PID publication fails

- Parent main SHA: `0c65b1490b53e4f2e2e7ffabc5ab8ddb22520072`.
- `client_background()` forks through `bb_daemonize(0)` and then atomically republishes the pidfile with the child PID/start-time identity. If the publication failed, it called `bb_perror_msg_and_die()`. On the BOUND path, the address and lease deadlines had already been committed by the event script; immediate exit could leave the router configured with no daemon to renew or expire the lease.
- Changed `client_background()` to return the publication error. The discovery-only `-b` caller exits nonzero without a lease; the post-BOUND caller schedules `DECONFIG_PENDING`, retries deconfiguration until successful, then exits nonzero. Added `udhcpc_background_failure_requires_deconfig()` policy coverage and checker assertions pinning both branches, the pending-deconfig transition and nonzero exit.
- No production build or local test is claimed because no checkout is mounted. Exact-head DHCP policy Actions and XY-C1 Build/TRX/artifact are pending on THIS COMMIT.
- Parent exact SHA `0c65b149`: p910nd #46289989769, MiniUPnP #46289989768 and AI handoff #46289989774 PASS. XY-C1 #46289470413 was still IN_PROGRESS on p910nd production SHA `a1718459`; it is not same-SHA evidence for this DHCP change.
- Resulting commit: THIS COMMIT.
- Next: inspect exact-head udhcpc regression/source-contract and XY-C1 results. If either remains pending, continue an independent DHCPv4 failover issue.

---

## 2026-11-30 01:30 CST (UTC+8) — Fix remaining p910nd EOF source-checker spacing

- Parent main SHA: `5630b2312df55846dfbeaa4f506a6b884902a1b7`.
- Exact SHA #46289740460: the GNU89/Werror ASan/UBSan C regression executable exited successfully; Python checker failed at line 115. `compact()` collapses whitespace runs but preserves one separator after the opening parenthesis, so the normalized source contains `p910nd_buffer_finish_after_eof( b->eof_read, ...)`.
- Added that missing separator to the expected normalized expression. This is checker-only; production p910nd and regression behavior remain unchanged.
- Exact parent AI handoff #46289740495 and MiniUPnP #46289740483 PASS; p910nd #46289740460 FAILED only at line 115. XY-C1 run #46289470413 on source `a1718459` was IN_PROGRESS at last observation.
- No local checkout is available; exact-head full runner result is pending on THIS COMMIT.
- Resulting commit: THIS COMMIT.
- Next: inspect exact-head p910nd Actions; once green, continue LAN DHCPv4 failover/leasefail edge cases and keep XY-C1 verification moving.

---

## 2026-11-30 — Correct p910nd timeout checker whitespace expectations

- Parent main: `a17184597ae3a099a5cdba0fae325db0af7e7a01`. The p910nd GNU89/Werror ASan/UBSan regression binary passed, including the new EOF/pending-byte matrix. The source checker then failed because its `compact()` helper collapses whitespace to one space but preserves spaces between tokens; the new assertions had incorrectly removed all spaces.
- Updated policy, write-buffer and timeout-source literals to match `compact()` output. This is checker/handoff-only; p910nd production logic and tests are unchanged.
- Exact-head p910nd checker rerun and XY-C1 Build/TRX/artifact are pending on this commit. On source SHA a171, XY-C1 #46289470413 was still in progress.

---

## 2026-11-30 — Drain accepted p910nd print data before idle-timeout EOF

- Parent main: `6c2627087d89010320965eff2a4620a67f8d1a2e`. In bidirectional `-b -t N` mode, idle timeout set `networkToPrinterBuffer.eof_sent = 1` unconditionally. If the printer was backpressured, data already accepted from the client remained queued and the loop exited, silently truncating the print job.
- Timeout now marks network input EOF (preventing more client reads) and only marks output EOF once the queue is empty or the output path has failed. `writeBuffer()` applies the same completion policy after partial writes; timeout handling is one-shot.
- Added a GNU89/Werror ASan/UBSan regression matrix for EOF with pending bytes, empty queues, output errors and non-EOF states; source checker pins the timeout transition and rejects premature direct EOF completion. Existing p910nd workflow watches all touched paths.
- Parent 6c WSD XML/NULL/high-byte regression #46289131872, Process inventory #46289131925, MiniUPnP #46289131901 and AI handoff #46289131891 PASS. XY-C1 #46289131942 and NVRAM #46289131867 were in progress at last poll. New p910nd and XY-C1 Actions are pending on this source SHA; no local test result is claimed.

---

## 2026-11-30 — Fix missing NULL definition in WSD regression fixture

- Parent main: `09987a32370f398e7111ffe003097af0778c9dac`. Exact-head WSD XML policy Action #46288939738 failed at C compilation, not at runtime: the new test used `NULL` without including `<stddef.h>`. Compiler diagnostic pointed to `wsd_boot_info_policy_test.c:44`.
- Added the required standard header and pinned it in `check_wsdd2_xml_reflection.py`. No production code change in this follow-up; it repairs the regression fixture that blocks validating the preceding NULL-safe parser fix.
- Parent exact-head Process inventory #46288939701 PASS. XY-C1 #46288939723 and HTTP/XML/MiniUPnP/NVRAM/AI jobs were in progress or pending at last poll. Exact-head reruns for this repair are pending.

---

## 2026-11-30 01:19 CST (UTC+8) — Prevent wsdd2 boot-info blank-line NULL dereference

- Parent main SHA: `5212bec8b8245cda06f8b79fe592bc0ec7123f32`. Exact-parent WSD XML reflection #46288690064, HTTP framing #46288690014, MiniUPnP #46288690217, Process #46288690061 and AI handoff #46288690028 PASS.
- `set_getresp()` has an optional `next` parameter: the error path checks `if (next)`, and production `init_getresp()` calls `set_getresp(buf, NULL)`. The empty/whitespace-only line branch nevertheless dereferenced `*next` unconditionally; a blank boot-info line could crash wsdd2.
- Added `wsd_boot_info_empty_line_result()` to return success and conditionally publish the continuation pointer. Added GNU99/Werror ASan/UBSan regression for NULL and non-NULL continuation pointers after whitespace trimming. The unsigned-byte whitespace regression remains in the same workflow.
- No local checkout was available, so no local test run is claimed. Exact-head XML reflection and XY-C1 Build/TRX/artifact are pending on THIS COMMIT.
- Parent SHA `5212bec` XML reflection/HTTP/MiniUPnP/Process/AI checks PASS; XY-C1 #46288690201 was still in progress.
- Resulting commit: THIS COMMIT.
- Next: verify exact-SHA XML workflow and XY-C1; then continue an independent module while any CI is pending.

---

## 2026-11-30 01:16 CST (UTC+8) — Fix wsdd2 boot-info signed-char whitespace handling

- Base main SHA: `852f0349da038de3e6dab8d8849967dbc9d1d9f1`.
- `init_getresp()` reads `/proc/sys/dev/boot/info` using `fgets()` and passes the data to `set_getresp()`. Four `isspace()` calls received plain `char` values; valid UTF-8 metadata may contain bytes above 0x7f, which become negative on signed-char targets and violate the ctype argument contract.
- Added `wsd_boot_info_is_space(unsigned char)` for the six ASCII C whitespace characters and replaced all four parser calls. Added GNU99/Werror ASan/UBSan tests for whitespace, control/DEL boundaries and high-bit bytes; wired the test and source assertions into `wsdd2-xml-reflection-regression.yml`.
- Exact-head XML workflow and same-SHA XY-C1 Build/TRX/artifact are required. No local checkout was available, so this regression was not run locally.
- Parent SHA `852f0349`: U2EC #46287745562, MiniUPnP #46287745573 and AI handoff #46287745604 PASS. Earlier XY-C1 #46286724942 completed Build/TRX/artifact on production SHA `7a950577`; that does not verify this WSD change.
- Resulting commit: THIS COMMIT.
- Next: check XML reflection Actions and XY-C1 on the exact new SHA; if any run remains pending, continue an independent module instead of waiting.

---

## 2026-11-29 — Correct U2EC log-writer checker delimiter

- Parent main: `23ba16e3c2e09673f1f7fe717e39dc4420ffdff0`. The U2EC GNU89/Werror ASan/UBSan regression passed, but source checker #46287609552 failed with `ValueError: substring not found`: the previous checker attempted to locate a function-body delimiter whose escaped newline sequence did not match the C source.
- Removed the brittle substring/body-slicing check. The source checker now asserts exactly one production call to `u2ec_log_write_message(fp, format)` and rejects `fprintf(fp, format)` anywhere in usbsock.c. This does not weaken the behavior check or modify production/test code.
- Exact 2561 U2EC test binary, MiniUPnP #46287410513, AI #46287410540 and Process #46287410563 PASS. Exact 2561 NVRAM #46287410514 remained in progress; XY-C1 #46287410500 remained in progress. Exact-head rerun is pending on this checker-only SHA.

---

## 2026-11-29 — Fix U2EC log-writer checker scope

- Parent main: `256184ab3fe6931100e30653fa5cf23648f398e1`. The new literal-log-message GNU89/Werror ASan/UBSan regression passed, proving percent conversion tokens are emitted unchanged. U2EC's source checker then failed because its generic function locator found the earlier `hotplug_print()` prototype and treated the next unrelated function body as its scope.
- Changed the checker to locate the final `hotplug_print(const char *format)` definition explicitly before asserting the `u2ec_log_write_message(fp, format)` call and absence of `fprintf(fp, format)`. Production code and tests are unchanged.
- Exact 2561 MiniUPnP #46287410513, AI #46287410540 and Process #46287410563 PASS; NVRAM #46287410514 and XY-C1 #46287410500 were IN_PROGRESS. Exact-head checker rerun is pending on this commit.

---

## 2026-11-29 — Write U2EC log messages as literal text

- Parent main: `63d0720cf3ef196083645f2006dd06a5fc3dab30`. `hotplug_print(const char *format)` called `fprintf(fp, format)` despite receiving no variadic arguments. Any log text containing a printf conversion such as `%s` or `%n` could consume nonexistent arguments, invoke undefined behavior, or write through an invalid pointer.
- Added `u2ec_log_write_message()`, which validates the stream/message and writes message bytes using `fputs()`; production now treats the log argument as data, never as a format string. Added a GNU89/Werror ASan/UBSan tmpfile regression proving `%s %n %08x` is emitted byte-for-byte, plus invalid-stream coverage.
- Updated the Makefile dependency, targeted workflow path filters and source checker. Exact-head U2EC and XY-C1 Build/TRX/artifact are pending. Parent 63d U2EC classifier regression/checker #46287010298, MiniUPnP #46287010322 and AI #46287010338 PASS.
- Hardware USB printer runtime / RT3352 L4 remains unverified.

---

## 2026-11-29 — Correct U2EC high-byte classifier source-contract assertions

- Parent main: `7a9505776041634957a0a69d798a845a51125680`. Exact U2EC job #46286725053 compiled and ran the GNU89/Werror ASan/UBSan regression successfully, including the new 0xe9/0xff preservation case. Its source checker then failed solely because its expected snippets included literal parentheses absent from the helper's correct expressions.
- Corrected the two assertions to match `*cursor >= (unsigned char)'a'` and `*cursor <= (unsigned char)'z'`. Checker-only correction; production C and regression behavior are unchanged.
- On exact 7a, Process #46286724924, MiniUPnP #46286724932 and AI #46286725139 PASS. NVRAM #46286724930 was IN_PROGRESS. XY-C1 #46286724942 was building (TRX/artifact pending). Infosvr, MiniUPnP, AI, Process, NVRAM and XY-C1 Build/TRX/artifact all PASS on exact parent 3080 (#46285845403/#45385/#45442/#45477/#45356/#45421).
- Exact-head checker rerun and XY-C1 Build/TRX/artifact are pending on this checker-repair SHA.

---

## 2026-11-29 — Make U2EC USB product-name classification safe for non-ASCII bytes

- Parent main: `3080db4bc3c612536e06b29b0a4f3ea788e5fbaf`. U2EC's `teststr_product()` passed raw `char` values from a USB product descriptor to `toupper()`. On targets where `char` is signed, bytes >= 0x80 become negative; passing those to the ctype API is undefined behavior and can index outside its classification table.
- Replaced locale-dependent ctype conversion with a dedicated ASCII-only uppercase helper that reads each byte as `unsigned char`, changes only `a..z`, and preserves all non-ASCII bytes. Product vendor/model matching remains compatible for its ASCII tokens.
- Added GNU89 regression coverage with high-bit bytes `0xe9` and `0xff`, plus a source-contract check that production uses the safe helper. Existing U2EC Actions workflow already includes the helper, fixture and testusb production source paths; exact-head U2EC and XY-C1 results are pending.
- Exact parent 3080 infosvr #46285845403, MiniUPnP #46285845385, AI #46285845442, Process #46285845477 and NVRAM #46285845356 passed. XY-C1 #46285845421 was still building at last poll; no Build/TRX/artifact PASS or L3 claim yet.

---

## 2026-11-29 — Preserve infosvr daemonization failure errno across socket cleanup

- Parent main: `c7fcde9ca6b400033cf6dff6b4878c7d39c879b8`. In `infosvr.c`, the `daemon()` failure path closed `g_fd4` before retaining the daemonization errno and then exited using whatever errno remained. A failed cleanup could mask the original failure.
- Added `infosvr_daemon_failure_cleanup()`: best-effort close, restore original daemon errno (unset errno becomes EIO), return stable nonzero status. infosvr resets the closed descriptor, prints the preserved diagnostic and returns 1.
- Added GNU89/Werror ASan/UBSan regressions for close-side errno clobbering, unset daemon errno and invalid descriptors. Integrated the fixture and source contract into the exact-head infosvr workflow; the XY-C1 workflow already includes all `trunk/user/infosvr/**` paths.
- On exact SHA `c7fcde9ca6b400033cf6dff6b4878c7d39c879b8`, HTTPD #46285525217, MiniUPnP #46285525170 and AI handoff #46285525282 PASS; Process #46285525174 was still in progress at last poll. The new infosvr regression and XY-C1 result are pending on this source SHA.

---

## 2026-11-29 — Align HTTPD and Process AP hostname-lock contracts

- Exact main `aae4d386e56ca648173dfdddce0afc75a3665ee1`: DNSMasq lifecycle #46285189428, WAN route #46285189434, MiniUPnP #46285189432, AI handoff #46285189435 and XY-C1 Build/TRX/artifact #46285189453 all PASS.
- HTTPD #46285189465 and Process lifecycle #46285189461 failed only at stale source-contract assertions for `update_hosts_ap()`: HTTPD expected a generic `if (status != 0)` before publication despite the real success-gated internal publish, while Process expected the removed two-argument `create_hosts_lan()` instead of `create_hosts_lan_internal(..., hosts_lock)`. Updated the checks to enforce lock → snapshot → success gate → internal publish → unlock and to require snapshot-failure logging before unlock. Production ordering is unchanged.
- The new exact-head reruns are pending; no HTTPD/Process PASS is claimed until their Actions complete. XY-C1 product L3 for the AP production fix is now confirmed by successful Build, TRX and artifact upload on exact SHA `aae4d386e56ca648173dfdddce0afc75a3665ee1`.

---

## 2026-11-29 — Repair stale AP DHCP source contracts across userland workflows

- Exact SHA `24e81119323f08461252cb777c89315d3dfc2fdf` passed WAN DHCP callback (#46284650219), IPv6 service-type (#46284650215), AI handoff (#46284650217) and MiniUPnP (#46284650195).
- The AP DHCP production fix `7c30a7dcc9950781f095a837a26bbbfe87684c8f` exposed older source contracts in DNSMasq, WAN-route, HTTPD and Process integration. Updated those checkers to follow the renamed internal hostname publisher and new no-argument BOUND retry helper; HTTPD now pins lock → lease snapshot → file/kernel publish → unlock and metadata commit → static host publish → callback success. The production ordering invariants remain asserted.
- Parent main `b0561b85d2a0e7fd78ff66bd5e6770579a99ea16` already passed infosvr-packets #46284862992, Process inventory #46284863006, AI handoff #46284863017 and MiniUPnP #46284862898. NVRAM #46284862961 and XY-C1 #46284862923 were pending at last poll. Exact-head reruns for the four repaired source contracts are pending for this checker-only commit.

---

## 2026-11-29 — Bound infosvr PID-file I/O retries under repeated signals

- Parent main SHA: `24e81119323f08461252cb777c89315d3dfc2fdf`. The PID-file owner read/write helpers retried `EINTR` without a limit, including the trailing EOF check; repeated signal delivery could leave daemon startup or cleanup in an unbounded syscall loop.
- Added an eight-consecutive-interruption budget to PID publication and owner matching. Successful byte progress resets the budget; persistent interruptions return `-1` with `errno=EINTR`, preserving fail-closed ownership behavior.
- Added injectable read/write syscall seams and GNU89 regression cases for transient and persistent EINTR during writes, PID reads and the trailing EOF read. The existing infosvr workflow already compiles the fixture and checks the corresponding policy/source contract.
- Host GNU89/Werror ASan/UBSan test and full source checker: pending local execution. Exact-head infosvr/AI/XY-C1 Actions: pending on this source commit; no L3/L4 result is claimed.

---

## 2026-11-29 — Align source contracts with serialized AP DHCP host publisher

- The exact-head WAN DHCP run `#46284395785` on `7c30a7dcc9950781f095a837a26bbbfe87684c8f` passed GNU89/Werror ASan/UBSan DHCP lease and NVRAM tests and `scripts/check_lan_dhcp_deconfig.py`. Its final inline source contract still expected the old direct lease-argument host writer and snapshot-before-lock sequence.
- The exact-head IPv6 service-type run `#46284395748` also failed because its source checker inspected the thin `create_hosts_lan()` wrapper rather than the renamed internal publisher containing checked IPv6 reads.
- Updated the WAN workflow assertions to require hostname lock → current NVRAM snapshot → internal publish → unlock, and the new no-argument BOUND/RENEW refresh path. Updated the IPv6 checker to inspect `create_hosts_lan_internal()`. Exact-head reruns remain pending for this checker-only commit.

---

## 2026-11-29 — Serialize AP DHCP host snapshot and publication

- `update_hosts_ap()` previously read `lan_ipaddr_t/lan_domain_t` before taking the hostname publication lock. A queued PID 1 refresh could snapshot lease A, wait while a newer BOUND callback publishes lease B, then publish A afterward and roll back `/etc/hosts`, `/etc/hostname` and kernel names.
- Acquire `DNSMASQ_HOSTNAME_LOCK_FILE` before the two-key NVRAM snapshot and hold it through staging, atomic file replacement and kernel-name updates. Added an internal publisher accepting the caller's lock descriptor; BOUND/RENEW and PID 1 retry now use the locked current-tuple path.
- Deconfig now waits for route/address/resolver cleanup and its static metadata transaction to succeed before publishing static host identity. If publication fails, it returns failure so BusyBox retains `DECONFIG_PENDING` and retries. The LAN DHCP source checker pins lock → snapshot → publish → unlock and metadata → hosts → success order.
- Parent main `09e8cd444b3f087074aa1d7814940d568e45f9e0` passed iNIC, Wireless, Watchdog, NVRAM, HTTPD, Process, USB, MiniUPnP, AI handoff and XY-C1 Build/TRX/artifact (run #46282848630). Exact-head WAN DHCP regression and XY-C1 validation for this new source SHA are pending; no parent artifact is attributed to the new SHA.

---

## 2026-11-29 — Fail closed when iNIC health check finds radio disabled

- `check_inic_mii_rebooted()` bypassed the RT3352 MII radio transition and issued `iwpriv RadioOn=0` directly when NVRAM said the radio was disabled. That path never isolated the iNIC switch port, despite the port being a security boundary.
- Routed the health-check force-disable path through `wireless_inic_radio_transition(0, ...)`. It now isolates first, still attempts radio-off if isolation fails, and publishes the off state only after both hardware operations succeed. Existing GNU89/Werror policy regressions cover disable ordering and isolation-failure power-off; source contracts pin this integration in both iNIC and wireless-radio workflows.
- Exact-head workflow and XY-C1 Build/TRX/artifact verification are pending for this commit.

---

## 2026-11-29 — Keep roadmap within the AI documentation hard limit

- Exact-head AI handoff run `#46281573093` on `df25dac4afb3a7ca667ec8af264f1fa5baaa5b64` failed only because `REFACTOR_ROADMAP.md` was 131,158 bytes against the 131,072-byte limit.
- Condensed the stale iNIC matrix narrative while retaining current MII/guest schedule behavior, cross-day regression coverage, exact iNIC PASS, XY-C1 production-header trigger and L3/L4 verification status. New roadmap size: 130055 bytes.
- Exact-head DHCPv6 udhcpc retry checker `#46281573169` and policy regression PASS; Process inventory `#46281573210`, MiniUPnP `#46281573118`, and DHCPv6 wait timestamp `#46281573154` PASS. XY-C1 `#46281573149` was still building; NVRAM and USB were still in progress at last poll.

---

## 2026-11-29 — Correct DHCPv6 retry source-check boundary

- Exact-head run `#46281396825` compiled and passed the GNU89/Werror ASan/UBSan retry-policy fixture. Its Python source contract then failed because the extracted Reply slice stopped immediately before `state = BOUND;` while the new ordering assertion expected that marker inside the slice.
- Corrected the half-open source range, added an integration assertion that every D6 script invocation captures the returned status, and cleaned up a duplicate comment / spurious log on an already-pending retry. No C compiler failure was reported by that run.
- Exact-head source-contract rerun and XY-C1 Build/TRX/artifact validation are pending for this correction commit.

---

## 2026-11-29 — Gate DHCPv6 lease state on event-script success

- DHCPv6 `d6_run_script()` discarded `spawn_and_wait()` status, allowing a failed `bound`/`renew` hook to move the client to BOUND and close its receive socket. Initial/expiry/NAK deconfig failures could also be followed by new discovery while stale configuration remained.
- Propagated option-parse and child status to the D6 state machine, gated BOUND on successful lease application, and added DECONFIG_PENDING to retry deconfig with sockets closed before resuming discovery/release. Retry persists through SIGTERM/exit as well.
- Exact-head GNU89/Werror ASan/UBSan, source-contract and XY-C1 Build/TRX/artifact validation are pending for this commit.

---

## 2026-11-29 — Make wireless guest schedule policy trigger XY-C1 validation

- The exact-head iNIC run `#46281050502` on `dc6a3c8972fd7d01b5d6a3c5c2ad862f74a01d2c` passed the GNU89 checked guest-schedule regression and source checker. No XY-C1 workflow run was created for that source SHA because the workflow path filter listed `net_wifi.c` but omitted its included production header `wireless_guest_schedule_policy.h`.
- Added the header to the XY-C1 push path filter and a detector contract test requiring that one production-header change triggers firmware validation. The workflow-file change itself also forces the next exact-SHA run through the build path.
- The new workflow/test commit must be verified by its own XY-C1 Build, TRX and artifact steps; no previous artifact is attributed to this SHA.

---

## 2026-11-29 — Keep overnight guest AP windows bound to the scheduled previous day

- The shared weekly scheduler had two cross-day false positives. A Monday morning could inherit the weekday overnight end even when Sunday used a daytime weekend window; early Saturday could inherit a Saturday weekend overnight end even when Friday used a daytime weekday window. The date-mask bits were correct, but the transition logic mixed today's time class with the previous day's selected day.
- Replaced the hand-written Saturday/Sunday/Monday cases with one rule: evaluate today's window using today's weekday/weekend class, then evaluate carry-over only against the previous day's selected bit and previous day's window class. This preserves real Friday→Saturday, Saturday→Sunday, Sunday→Monday and weekday overnight carry-over.
- Added GNU89 regression cases for both false-positive transitions and valid overnight carry-overs; the iNIC checker now pins previous-day category selection and the new test. Exact-head iNIC/Wireless regressions and XY-C1 Build/TRX/artifact validation are pending for this source SHA.
- Parent main SHA: `e8ab821de8e713d09385b0c2952fe4bff4464207`; no firmware or physical-router result is inferred from prior runs.

---

## 2026-11-29 — Parse DHCPv6 option codes and lengths at their full 16-bit width

- The prior parser rejected nonzero high bytes in DHCPv6 option-code and option-length fields and narrowed nested TLV lengths to one byte. RFC 8415 defines both fields as 16-bit; unknown options must be skipped rather than causing the packet to be discarded.
- Added network-order code/length decoders and used them in top-level/nested validation, option lookup/copy, environment export, IAADDR scanning and cached IA_NA retransmission. Unknown 16-bit codes are treated as opaque TLVs; 256-byte payloads parse, while truncated extended-length TLVs fail closed.
- Regression fixtures cover unknown code 0x0102, a complete 256-byte payload and a one-byte-truncated version. Exact-head GNU89/Werror ASan/UBSan, source-contract and XY-C1 Build/TRX/artifact checks are pending for this commit.

---

## 2026-11-29 — Correct LAN DHCP transition checker whitespace contract

- Exact-head WAN DHCP callback run `#46279680353` on `a788d99f29a466f6d2cc8a93bdb29d2428d17f74` reached `scripts/check_lan_dhcp_deconfig.py` and failed at line 509. The new assertion expected a whitespace-free call, but the existing `compact()` helper collapses whitespace to single spaces rather than removing it.
- Corrected the source contract to match the helper's actual normalization and re-evaluated all AP preflight/stop/target-mode/router fail-closed ordering assertions against the fetched main source. The C policy regressions that ran before the checker reported PASS; the job as a whole remains FAIL until this descendant is validated.
- The exact-head XY-C1 Build/TRX/artifact workflow from `a788d99f29a466f6d2cc8a93bdb29d2428d17f74` was still in progress at this checkpoint; no L3 result is inferred.

---

## 2026-11-29 — Retire the AP LAN DHCP client during AP→router transitions

- `stop_lan(is_ap_mode)` receives the target operating mode. The old code stopped `udhcpc_lan` only when the target was still AP mode, so switching AP→router left the previously started DHCP client alive. It could renew later and overwrite the router's static bridge address and default routes.
- Stop the LAN-specific client before either mode's teardown and fail closed if its identity/stop path reports an error. Snapshot the old `lan_ipaddr_t` before the release/deconfig callback updates temporary metadata, so router-mode conntrack cleanup still targets the address that was actually active.
- Added source-integration regression assertions for both modes, pre-stop address capture, and the router-mode failure gate in `scripts/check_lan_dhcp_deconfig.py`.
- Parent main SHA: `8b5e0be70d3f1e8f5e4fc0eeb73de46d5ca96c1c`. Exact-head LAN DHCP workflow, dependent checks and XY-C1 Build/TRX/artifact validation are pending for the new source SHA; no firmware result is inferred from earlier commits.

---

## 2026-11-29 — Enforce RFC 8415 DHCPv6 DUID payload bounds

- The preceding DHCPv6 hardening accepted Client ID and Server ID TLVs with a two-byte payload containing only the DUID type and no identifier. RFC 8415 §11.1 requires 1–128 identifier octets after the 16-bit type, so the complete option payload must be 3–130 bytes.
- Tightened the shared DUID payload validator to the RFC length bounds and expanded the GNU89/Werror ASan/UBSan fixture for type-only, minimum, maximum and oversized payloads. The DHCPv6 Status Code remains a separate 16-bit field and correctly accepts a two-byte payload.
- Exact-head udhcpc and XY-C1 validation for this follow-up commit are pending. Parent SHA `2ce73987a4ff6c3788f88d01af83b16d005d82b1` had udhcpc #46279081123, DHCPv6 wait timestamp #46279081160 and Process inventory #46279081109 PASS; NVRAM #46279081168, USB storage #46279081119 and XY-C1 #46279081170 were still in progress at handoff.

---

## 2026-11-29 — Bound DHCPv6 TLV traversal and honor IAADDR lifetimes

- Both `d6_find_option()` and `option_to_env()` advanced to the next TLV and then subtracted `option[3]` from the new pointer, reading the next option's length (or past the buffer) instead of using the current option's captured size. `option_to_env()` also failed to check the declared payload before reading nested IA_NA/IA_PD, IAADDR and IAPREFIX fields.
- Added a bounded TLV-size helper and used the captured size in both loops. Nested IA options and IAADDR/IAPREFIX are length-checked before access. IAADDR preferred/valid lifetimes are decoded from network byte order; zero valid lifetime and preferred>valid addresses are discarded. IAPREFIX offsets now include both 32-bit lifetimes before the prefix-length/prefix. The selected address matches the last usable address exported to the event script.
- Removed the old 16-second minimum that extended server-supplied 1–15 second lifetimes; the existing signed-safe upper bound remains. An IA_NA Reply with no usable IAADDR deconfigures and restarts discovery. Added GNU89/Werror ASan/UBSan policy regression cases and exact-source contracts; exact-head Actions pending. RFC 9915 Sections 18.2.10.1 and 21.6 require discarding valid-lifetime-zero leases and addresses with preferred lifetime greater than valid lifetime.

---

## 2026-11-29 — Align HTTPD security contract with shared LAN lease constants

- The preceding checker update at `a7117185580fe6d873c2b8a19f7a569fbc8a4b4f` corrected `scripts/check_lan_dhcp_deconfig.py`; WAN DHCP callback #46276598127 PASS and XY-C1 #46276598173 PASS on that exact SHA.
- HTTPD security still embedded one stale assertion requiring a duplicated `LAN_DHCP_DEFAULT_LEASE_SECONDS 3600U` definition. The LAN callback policy now aliases the shared `DHCP_LEASE_DEFAULT_DURATION_SECONDS`; updated the inline Python contract accordingly. No runtime source changes; exact-head HTTPD rerun pending.

---

## 2026-11-29 — Send DHCPDECLINE to the server that issued a rebinding ACK

- The udhcpc client accepts an alternate server's DHCPACK while in REBINDING and later commits that server ID for future renewals. But the ARP-conflict path ran before that commit and built DHCPDECLINE using the *previous* `server_addr`. In a multi-server deployment, the server that actually allocated the conflicting address could therefore ignore the decline and keep the address allocated.
- Resolve the ACK's effective server identifier before sending a conflict DHCPDECLINE, using the same rebinding/address-less compatibility policy as the post-ACK server commit. Save that exact identifier for `DECLINE_PENDING` retries when the first send fails. Added policy regression coverage for an alternate rebinding server and an address-less initial offer, plus source-order/call-site contracts. RFC 2131 uses the server-identifier option to identify the server in DHCP messages; see sections 3.1/4.3.3.
- Exact-head networkmap lifecycle #46274654677, AI handoff #46274654572 and MiniUPnP bounds #46274654568 PASS on `d87814f0407d7d4b31df9b3f404d06bea081dfbb`. XY-C1 #46274151194 PASS on product source SHA `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`: Build XY-C1, TRX output verification and artifact upload all PASS. The new DHCP source commit still needs its own exact-head regression and firmware validation.

---

## 2026-11-29 — Add networkmap lifecycle lock paths to pull-request CI

- Exact-head networkmap run #46274481114 on `4f920f5e81acd1246209bb817965e357e099640a` passed the new lifecycle-lock C regression and source contracts, then failed at the final workflow-path contract: the two new lock files were present in `push.paths` but missing from `pull_request.paths`.
- The earlier source-filter edit only updated the first occurrence of `services.c`; this commit adds the lock header and regression path to the PR filter as well. The checker already requires exactly one entry in each filter. This is workflow-only; production code and regression tests are unchanged. Exact-head networkmap rerun pending.

---

## 2026-11-29 — Correct the networkmap lock-path source-contract ownership

- Exact-head networkmap run #46274331292 on `4685661015ddf8379c4385f9ac8b82beb7d0ad15` again ran every GNU89/Werror ASan/UBSan C regression successfully, including the new lifecycle lock test, but the source checker failed at line 367. It incorrectly looked for `NETWORKMAP_LIFECYCLE_LOCK_FILE` in the C test file even though that constant is defined in the lock policy header.
- Moved that assertion to the header contract and kept the test-file assertions scoped to symbols and cases that the test actually contains. This is a checker-only correction; production source and regression code are unchanged. Exact-head networkmap rerun pending.
- AI handoff contract #46274331285 PASS on the failed source-checker's SHA. XY-C1 #46274151194 was still IN_PROGRESS on unchanged product-source SHA `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`.

---

## 2026-11-29 — Correct the networkmap lifecycle wrapper source-contract signatures

- Exact-head networkmap run #46274151326 on `37d98c20ea145b1898eb2f0a19b913d1fde56fb4` ran all GNU89 ASan/UBSan C regressions successfully, including the new fork-based lifecycle-lock test, but the final Python source checker failed before its new wrapper assertions: the checker searched for a literal `int start_networkmap(...)`, while `services.c` uses the repository's return-type-on-the-previous-line style.
- Corrected all three wrapper lookups to match function names without assuming same-line return types. This is a checker-only correction; no production source or test behavior changed. The exact-head Networkmap workflow must rerun on THIS COMMIT; XY-C1 #46274151194 remains in progress on the unchanged production-source parent SHA `37d98c20ea145b1898eb2f0a19b913d1fde56fb4`.

---

## 2026-11-29 — Serialize concurrent networkmap lifecycle transitions

- `start_networkmap()`, `stop_networkmap()` and `restart_networkmap()` previously had no common lifecycle lock. Two RC invocations could both inventory networkmap as ABSENT, launch separate detached scanners, then race their otherwise-atomic PID-file publications. A later PID-file winner does not stop the first scanner, so process duplication and orphaned scan work were possible.
- Added a stable, symlink-resistant `/tmp/.networkmap.lifecycle.lock` with bounded acquisition, inode/mode/owner checks and bounded interrupted unlock handling. All three public RC transitions now hold the same lock for the complete scan/launch/refresh/stop operation; internal unlocked helpers prevent recursive acquisition when restart must start an absent daemon.
- Added GNU89/Werror ASan/UBSan regression coverage for cross-process exclusion, wait/release, stable inode, mode, symlink and hard-link rejection. The dedicated regression passed locally. Exact-head networkmap and XY-C1 Build/TRX/artifact runs for THIS COMMIT are pending; no L4 hardware result is claimed.

---

## 2026-11-29 — Validate wireless guest schedule syntax before arithmetic

- `wireless_guest_schedule_time_allowed()` previously checked only field lengths before subtracting `'0'` from schedule bytes. An exact-width but malformed weekday mask or HHMMHHMM value could therefore be interpreted as a nonsensical time and produce an unintended guest-AP enable window.
- Added bounded exact-width validation for the seven-bit day mask and both eight-character ASCII HHMMHHMM windows, including 00–23 hour and 00–59 minute bounds. Absent or malformed values preserve the explicit legacy unrestricted fallback; valid windows and overnight behavior are unchanged. Added GNU89 malformed-value regressions and strengthened the iNIC source contract. Isolated `-std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined` policy regression PASS locally.
- Exact-head iNIC Actions and XY-C1 Build/TRX/artifact for this atomic main commit must be checked before claiming current-source validation or L3; physical L4 remains NOT VERIFIED.

---

## 2026-11-29 — Normalize shared flash_mtd_read() failures to negative statuses

- Followed the factory EEPROM exact-read change in `0fad5254dcc713316fdb278f9cd5b52ef6a4b5cb` with a shared API correction: `flash_mtd_read()` returned positive 3 for seek failure and positive 1 for short read, although callers commonly treated nonnegative results as success. It now returns negative named errors for invalid/open/range/I/O/seek/short-read cases; only a complete requested read returns 0.
- Added GNU89 tests for seek status and exact/short/failed read lengths. Extended the dedicated EEPROM MTD Action with ASan/UBSan execution, source-contract assertions and push/PR path filters for the shared API.
- Isolated GNU89 `-Wall -Wextra -Werror` ASan/UBSan policy tests pass. Exact-head EEPROM/MTD, Process and XY-C1 Actions for this source change are pending; no hardware/L4 result is claimed.

---

## 2026-11-29 20:55 CST (UTC+8) — Align handoff verification heading with validator

- Exact-main AI handoff run #46264471631 failed on the required section heading: the handoff used `## Exact verification`, while the contract requires `## Verification boundary`. The section already records L3 XY-C1 evidence and explicitly marks L4 physical hardware as NOT VERIFIED.
- Renamed the heading only; verification statements and source baselines were not changed. No product source changed.
- The documentation validator must be rerun on the new exact main SHA before considering the handoff contract green.

---
## 2026-11-29 20:49 CST (UTC+8) — Restore exact atomic-main handoff validator wording

- Exact-main AI handoff documentation run #46263952121 failed in the cross-session execution rule because the required literal phrase `one atomic main commit` was interrupted by Markdown backticks around `main`. The handoff already required atomic multi-file commits and non-forced expected-parent updates; this was a formatting mismatch, not a missing development rule.
- Reworded the handoff sentence to contain the validator's exact phrase while retaining the `main` branch identity and the full blob/tree/commit/compare-and-swap requirement.
- No product source changed. A local checkout is unavailable, so the documentation checker was not run locally; the new exact-head AI handoff Action must verify this correction. The previous failure was run #46263952121 on SHA `f7de893872db26592e46378d7bd25c4ab8bb0a4a`.

---
## 2026-11-29 — Persisted-clock boot-status fix and exact-source validation complete

- Product-source commit `63d97c75ddb6496a75a7f96f3b633eceee2538c6` carries the `storage_load_time()` status propagation change. The subsequent commits `fe2afabeaf5bde4a40a96430acd091caf0c5c4af`, `1c2a9f3777d3c1a7495cb543d18e5feb06b1d1a3`, and `172210dedcc34df28e250574547fc381d241b4d1` only changed governance docs or source-contract scripts; compare from product SHA to main confirms no later production-source edits.
- XY-C1 #46262878673 completed SUCCESS on exact product SHA `63d97c75ddb6496a75a7f96f3b633eceee2538c6`: Build XY-C1 PASS, TRX verification PASS, artifact upload PASS. L3 VERIFIED for that exact product source. L4 hardware NOT VERIFIED.
- Process lifecycle umbrella #46263661376 completed SUCCESS on exact main SHA `172210dedcc34df28e250574547fc381d241b4d1`. This includes the GNU89 persisted system-time parser/restore-status regression and the shared-library/RC integration boundary checker after correcting its stale flash source slice.
- AI handoff documentation #46263661379 PASS and MiniUPnP descriptor bounds #46263661413 PASS on exact SHA `172210dedcc34df28e250574547fc381d241b4d1`. Earlier on the same main tip, HTTPD authentication/security #46263253354 and AliyunDrive WebDAV #46263253358 also PASS.
- Corrected the PID 1 dashboard row to record the exact-source L3 result. No MIPS runtime or physical hardware/L4 result is claimed.

---

## 2026-11-29 20:46 CST (UTC+8) — Scope firmware-flash lifecycle contract to the actual function body

- Process umbrella #46263253345 failed at `scripts/check_process_lifecycle_integration.py:899` after the preceding process, storage, and RC policy regressions succeeded. The checker defined `flash` as every byte from `flash_firmware()` through the later `storage_load_time()` definition, unintentionally including unrelated RC notification dispatch functions.
- That oversized region contains a legitimate `stop_vpn_client()` invocation for the `RCN_STOP_VPN_CLIENT` notification (around the later notification dispatcher), although `flash_firmware()` itself exclusively uses the lifecycle-lock-owned stop entry points. Thus the assertion rejecting legacy wrappers was testing unrelated code and falsely failed.
- THIS COMMIT replaces the broad text slice with the existing brace/comment/string-aware `c_function_body()` extractor. All existing firmware-update assertions now apply to the actual function and retain their lifecycle-order checks. No product source changed.
- On source SHA `63d97c75ddb6496a75a7f96f3b633eceee2538c6`, the RC PID 1 clock initialization policy, persisted system-time parser/restore-status regression, dev_init shell policy, copyscripts CA checks, RWFS policy/integration and multiple process lifecycle tests passed in Process run #46263253345 before the unrelated flash-region checker failure.
- AI docs #46263253357, MiniUPnP #46263253370, HTTPD auth/security #46263253354 and AliyunDrive WebDAV #46263253358 PASS on checker/docs SHA `1c2a9f3777d3c1a7495cb543d18e5feb06b1d1a3`. XY-C1 #46262878673 remains IN_PROGRESS on exact product-source SHA `63d97c75ddb6496a75a7f96f3b633eceee2538c6`; Build still running, TRX and artifact pending. No L3 claim.
 
---

## 2026-11-29 20:40 CST (UTC+8) — Make PID 1 persisted-clock integration assertion whitespace-tolerant

- Process lifecycle umbrella #46262878272 failed on product-source SHA `63d97c75ddb6496a75a7f96f3b633eceee2538c6` at `scripts/check_dev_init_boot.py:862`. The assertion expected `rc_first_service_start_status(boot_services_status, storage_time_status)` without whitespace; production code intentionally wrapped the call after the opening parenthesis. The source fix itself was not implicated.
- The preceding PID 1 clock initialization regression, `dev_init_boot_policy.sh`, and `copyscripts_ca_status.sh` passed. The new persisted-time parser/restore-status regression was skipped because the brittle source assertion stopped the compound step first.
- THIS COMMIT changes the source contract to use a whitespace-tolerant regular expression and explicitly verifies the loader call precedes the merge. The new host regression already passed locally with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan. Exact-head Process rerun pending.
- AI handoff documentation #46263080270 PASS and MiniUPnP #46263080231 PASS on docs-only SHA `fe2afabeaf5bde4a40a96430acd091caf0c5c4af`; roadmap is within its 131,072-byte hard limit. XY-C1 #46262878673 remained in Build, with TRX and artifact steps pending. No L3 claim for the new source SHA.

---

## 2026-11-29 20:34 CST (UTC+8) — Trim duplicated roadmap queue detail to satisfy the handoff size contract

- Exact-main AI handoff run #46262878801 failed on product/source SHA `63d97c75ddb6496a75a7f96f3b633eceee2538c6` because `REFACTOR_ROADMAP.md` was 131,571 UTF-8 bytes, exceeding the validator's 131,072-byte hard limit. The code and handoff section checks had not yet been evaluated by that run.
- Removed the newly duplicated long PID 1 queue paragraph; the whole-repository PID 1 dashboard row retains the persisted-clock defect, implementation summary and pending L2/L3 boundary. The roadmap is now 130939 UTF-8 bytes.
- This is a documentation-only correction. Product source remains `63d97c75ddb6496a75a7f96f3b633eceee2538c6`. Process lifecycle inventory #46262878214 and Wireless radio state #46262878831 passed on that source SHA. XY-C1 #46262878673 was still building at the last check; Process lifecycle umbrella #46262878272 was still running. The next exact-head AI docs validation is pending. No new firmware or hardware result is claimed.

---

## 2026-11-29 20:31 CST (UTC+8) — Propagate persisted-clock restore failures into boot readiness

- PID 1's `storage_load_time()` safely rejected malformed/unsafe state and logged open/read/clock failures, but returned `void`; `init_router()` therefore could report READY even when a non-RTC router could not restore its saved clock. The clock could remain at the fallback build date, impairing time-dependent services without a DEGRADED boot result.
- The loader now returns normalized positive errno on actual restore failures, treats a missing first-boot time file and a stale pre-baseline timestamp as non-errors, preserves the first error if close also fails, and feeds the result into `boot_services_status`. PID 1 still proceeds with independent service startup and can process recovery events in DEGRADED state.
- Extended the existing GNU89 persisted-time policy regression for optional ENOENT, other open errors, empty-errno fallbacks and first-error retention; extended the Process source-contract checker to pin the loader/caller path. The existing workflow already builds this test and runs the checker. Local checkout is unavailable; exact-head Actions will provide CI validation. No L3/L4 result is claimed for this new source SHA.

---

## 2026-11-29 20:17 CST (UTC+8) — Restore the indexed inventory entry for dev-log part 045

- Exact-main AI handoff documentation run #46261449744 failed on tip SHA `08ed437f88d0ad8f1b561c35b2c4e308a1c4ba05`. The first causal failure was `archive inventory mismatch`: `docs/dev-log/2026-11/part-045.md` existed, but its metadata appeared only in a prose bullet at the bottom of `docs/dev-log/INDEX.md`; the validator enumerates shards from the pipe-table rows.
- Added the missing table row with the existing archive's exact 100-record count, 93,397-byte size and blob SHA `4e46852049ab3352c28c12342805a1a48ad8c495`. The archived shard itself is unchanged. This is a documentation-governance correction; product source did not change.
- The correction's exact-head AI handoff Actions result is PENDING at commit creation. No local checkout was available, so the validator was not run locally. No L3/L4 result is claimed.

---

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

