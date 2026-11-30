# Current continuation checkpoint — 2026-11-30

## Current repository state

- Repository: Arlene206/padavan-4.4-2; source development remains on main.
- Parent main SHA for the U2EC PID-file writer reliability slice: `4e26e15e27e9afacc232d2903963227be97b81d6`.
- On exact SHA `4e26e15e27e9afacc232d2903963227be97b81d6`, U2EC bounded FIFO/TCP/select regression #46384713893 PASS (both GNU89/Werror ASan/UBSan compile/runtime and production source checker); AI handoff #46384713976, 802.1x #46384713853, NFQUEUE #46384713943, MiniUPnP select #46384713841 and MiniUPnP UDP #46384713889 PASS.
- XY-C1 run #46384353707 belongs to the older source SHA `15d653d11a198dbd4203f85ce43095afa265f3e6`; it was IN_PROGRESS at last poll and is not a result for SHA `4e26e15e`.
- Earlier Samba transaction journal fix `90f19afd80a7efe684630eff4ea0dcf4cfaa6544`: Samba #46382244198, NVRAM #46382244171 and XY-C1 build/TRX/artifact #46382244139 PASS. No physical-router runtime result is claimed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify. Bootstrap/protocol/branch recovery completed once; do not repeat absent material state change.
# Cross-session execution mandate

Continue the same implementation stream: inspect the active defect, change production source, add a focused regression, create all blobs and one complete Git tree, create one atomic main commit per logical slice parented to the exact current main SHA, then update main with force:false and expected_sha. Never publish file-by-file commits, force-push, create development branches or use PRs.

Check push Actions for the exact resulting SHA only. PASS continues, FAIL is diagnosed and corrected, and PENDING does not block independent work. Before context exhaustion, finish a safe slice, inspect its committed diff and leave an accurate checkpoint. Do not manufacture no-op commits or repeat completed audits.

## Verified source milestones

- `20a8025eedd6e5ca2b290ecbefb65b4d1cdf2119`: RAETH pseudo-netdev unregister was moved out of `ndo_uninit` to avoid recursive RTNL locking. Dedicated RAETH workflow #46366406596 and AI docs #46366406665 PASS on `77ed2987`; exact-main switch CLI #46366854796 PASS on `2f17f8c`. XY-C1 #46365914516 completed `Build XY-C1`, `Verify TRX output` and artifact upload successfully on this exact production SHA. L3 is verified; physical-router L4 remains unverified.
- `9b5412af9300837cb90592c74150cc88bc27e0ba`: DHCPv6 DUID generation now fails closed when no usable hardware identity is discovered. `gethwid()` preserves SIOCGIFCONF errors and returns ENODEV for an empty Ethernet/IEEE802 inventory; `get_duid()` refuses to publish a zero-length DUID. The GNU89/ASan/UBSan DUID policy regression and complete DHCPv6 IA publication workflow #46353404347 PASS; DHCPv6 callback retry #46353404062 and AI handoff #46353404400 PASS. XY-C1 #46353404129 is IN_PROGRESS; no Build/TRX/artifact or target-runtime claim yet.
- `4505bfc4fd97e7b7179d8d5bede228018e99f851`: corrected the IGMPproxy source checker so the zero-upstream VIF assertions are defined before use, and restored the exact handoff phrase expected by the documentation contract. IGMPproxy workflow #46353316448 and AI handoff #46353316402 PASS. Target multicast/hardware L4 remains unverified.

- `acef1caec22e5a865b30e529e08a9107f9af6005`: repaired IGMPproxy patch/apply source alignment and VIF call-site source contract; exact IGMPproxy workflow #46352425112 PASS. This commit adds explicit fail-closed zero-upstream behavior.

- `8b5ce630c578b19879b61548a64e652a08cad649`: FRP archive fetch now retains TLS CA verification, validates a private staged tar archive and publishes atomically; exact fake-Wget regression is committed (new exact-host Actions should be checked if applicable).
- `bb7a04e26bd98360f61349c55f24e873c0f03b60`: Dropbear host-key transaction staging no longer relies on BusyBox mktemp, which is disabled in this firmware. Private staging allocation uses bounded exclusive mkdir attempts. Exact Process lifecycle regression #46350972560 and Process lifecycle inventory #46350972512 PASS; same-SHA XY-C1 #46350972529 was still building at the last check.
- `63736e7c264e18996d374a7b31c000fec9db2f6c`: Networkmap NBNS discovery now rejects responses unless transaction ID matches outbound query 0x8796 and opcode is a response, in addition to peer address/port and complete-name bounds. Process inventory #46350776803 PASS; initial exact Networkmap run #46350776854 hit a stale source-check assertion, then checker was corrected in 079fefaa and its exact rerun PASS.
- `fb6ea6100b1ec110d33c55f396d39fa0720dcbf9`: Dropbear host-key rotation now stages and validates the complete replacement set before publication and records state to roll back or recover an interrupted rename transaction. Exact Process lifecycle regression #46350577837 and inventory #46350577799 PASS; same-SHA XY-C1 #46350577844 was still building at the last observation.

- `4a195731f7d3417122ab5d8482df85406d9fdb24`: MTD save-failure/retry and Python source/CLI status contracts PASS (#46344413835); AI docs #46344413891, MiniUPnP UDP #46344413922, NFQUEUE #46344413845, 802.1x #46344413858 and MiniUPnP select #46344413837 PASS. TTYD XY-C1 #46343099111 finished with Build, TRX and artifact upload PASS. MTD XY-C1 #46344246991 on product-source ancestor `e5e3c06f` remains IN_PROGRESS at Build.
- `b8a84562180d73d5859e275e08ea54700eb5a7b6`: added the isolated MTD save retry test to a dedicated host workflow and initial helper status contract. First exact run #46344059589 exposed that local-only status did not update the script-level `result` consumed by `exit $result`; its MTD failure injection correctly rejected the false-success exit. The helper is corrected to retain global first-error state and return the same status, with a per-process hash staging suffix enforced by the checker; exact rerun pending.
- `8c24cdf7309af5199f5a4984ab648b60b2ff6927`: atomic Redsocks country-zone download publication with partial-transfer cleanup/retry and exact runtime/source-contract verification. Redsocks #46343680221, AI docs #46343680242, MiniUPnP UDP #46343680215, select #46343680230, NFQUEUE #46343680231 and 802.1x #46343680323 PASS. The preceding `e8298628` CI failure was a malformed generated shell test line 514; corrected test fixture and checker passed on this exact SHA.
- `da116f0f86743a45d120bcb10061b1a7b7b4b590`: ttyd rejects zero/zero-padded-zero service ports; exact Process checked-NVRAM regression #46343098960 and AI docs #46343098943 PASS; XY-C1 #46343099111 remains in progress at Build with TRX/artifact pending.
- `da116f0f86743a45d120bcb10061b1a7b7b4b590`: `ttyd_normalize_port()` now rejects zero and zero-padded zero after decimal normalization. Exact Process lifecycle/ttyd regression #46343098960 PASS; AI docs #46343098943 PASS; Process inventory #46343099026 PASS; MiniUPnP UDP #46343099041, select #46343099017, NFQUEUE #46343099014 and 802.1x #46343098933 PASS. Exact XY-C1 #46343099111 still IN_PROGRESS at Build when last polled; TRX/artifact pending.
- `3807d16db9ea767a8dda76a14927b74ebe957fd5`: infosvr transaction-ID source contract correction; exact infosvr #46342800168 and AI docs #46342800173 PASS.
- `3807d16db9ea767a8dda76a14927b74ebe957fd5`: corrected the infosvr checker to expect the updated transaction-ID regression PASS message after #46342670100 exposed that single stale assertion. Exact infosvr #46342800168, AI docs #46342800173, MiniUPnP UDP #46342800220, select #46342800159, NFQUEUE #46342800178 and 802.1x #46342800188 PASS. XY-C1 #46342800162 skipped Build/TRX/artifact because no additional product-source input changed in this checker/docs correction; production infosvr SHA `1a9294e6` XY-C1 #46342670269 remains IN_PROGRESS at Build when last polled.
- `1a9294e6cab31b57e54ff34d1045bf78096ebdee`: infosvr GETINFO / GETINFO_MANU response headers now echo the request transaction `Info` field; exact GNU89/Werror ASan/UBSan policy binaries PASS, source contract initially failed only on obsolete test output text and was corrected in `3807d16d`.
- `0bf77ae4503decb7f00a37b53164cf039153f8f4`: Networkmap DHCP lease-file missing-path cleanup uses a bare return matching the helper's void signature; exact Networkmap signal stability #46342459519 PASS.
- `0bf77ae4503decb7f00a37b53164cf039153f8f4`: Networkmap `lookup_dhcp_list()` now uses a bare return when the DHCP lease file is unavailable and removes unused locals/counter. Exact networkmap signal-stability workflow #46342459519 is IN_PROGRESS; its source contract has not yet completed.
- `06d866fb4e6e2b1933cabfde961d552e4130d73d`: p910nd lock metadata requires a regular, single-link inode owned by the effective daemon UID and not group/other writable; new lock files use mode 0600. Exact p910nd SIGPIPE/lock regression #46341985986 PASS.
- `14a27188866996859a58273240ac6102f1c76e6f`: LPRng zero ACK is sent as one binary byte using the MSG_NOSIGNAL socket-send adapter; exact LPRng regression #46341408412 PASS.
- ff64b194ad733fcdc33f3cf24fca068614fcac48: MiniUPnP NAT-PMP/PCP/SSDP truncated UDP datagrams rejected before parser dispatch; exact SHA UDP #46319682115 PASS.
- 781fd47760a0de67e261eaea59cd4fe65a4d62df: optional NFQUEUE IPv4/UDP frame validation and netlink truncation check; exact #46320510093 PASS; optional MIPS runtime NOT VERIFIED.
- cc0f0e6148e526a10b978b2819ea054b303a7b23: 802.1x async signal callback deferral and select fd bounds; checker correction e4346a622d168025917fc246579e3e48c3dffc3c validated #46321407336 SUCCESS.
- 1dac74697dea701007d0d284cfd128a1790dcd57: self-contained vsftpd privsock policy header; exact #46321572307 PASS and companion MiniUPnP/NFQUEUE/802.1x/select/Process checks PASS.
- fbf1122aebef6f410387ad0cbc3c2350df812048: lossless development-log rotation; exact AI docs #46322437605 PASS.
- cddcefce736bab8f39a7cabd62f7e775d9bc47f6: manual DDNS hostname result-publication failure propagated to PID 1 notification result.
- 126a33768b143be8558dedd3d941145f5a819227: wireless restart proceeds with AP/WDS/AP-client startup after reload-marker NVRAM publication failure, while preserving the first error in aggregate status.
- 69c19bb204c4ec8094817bcd8b5f3ac7bf7f8ae8: Process inventory checker aligned with sticky wireless restart status; exact #46324959835 PASS.
- 883d91a44222bdd00cc05a1516fd145f994a6755: NTP client and server receive paths pass input MSG_TRUNC, allowing exact 48-/68-byte checks to reject oversized truncated datagrams. Exact NTP regression #46325720777 PASS; AI docs #46325720775 PASS; Process inventory #46325720792 and lifecycle inventory #46325720819 PASS; MiniUPnP UDP #46325721053 PASS. Matching-SHA XY-C1 #46325720763 remained IN_PROGRESS at last check.
- 78d1443ccf49716fa617225f9ed412592e002503: manual LAN startup refuses to publish new resolver contents if adding the configured gateway route fails; route failure preserves the previous resolver and propagates errno. First exact XY-C1 #46325853424 and WAN callback #46325853435 failed only because net_lan.c appeared twice in XY path registration; the duplicate was removed in the following path-filter correction.
- 9ecc97824c72e0e6bcf940568ef8a3194ae20aac: LAN DHCP deconfig defers static resolver publication until DHCP route removal, static interface restoration and configured static gateway route setup all succeed; the regression covers success and each fail-closed condition. Exact-head checks were still running at checkpoint.
- dbe054d231bc5eeb094b12625759d3e16b242149: corrected the XY-C1 path detector registration for manual LAN resolver inputs. Exact WAN DHCP callback #46325986520 PASS, Process inventory #46325986532 PASS, AI handoff docs #46325986551 PASS. Matching-source XY-C1 #46325986518 was IN_PROGRESS at last check. The following 078ad763... commit has the same tree but no file changes; do not claim an exact-SHA run for that no-op commit.
- a9a04c065b38d645385bc13e67443772d5cf2666: static-ARP rollback validates the saved snapshot and attempts every previous binding while retaining successful restores. Exact DNSMasq lifecycle #46327219237, AI handoff #46327219268, Process inventory #46327219378, Process regression #46327219352 and XY-C1 #46327219359 PASS. XY-C1 Build, TRX verification and artifact upload all PASS on this exact SHA; L4 remains NOT VERIFIED.## Active task

## Active task

### U2EC PID-file publication EINTR retry bounds — exact-SHA validation

- Parent main SHA: `4e26e15e27e9afacc232d2903963227be97b81d6`.
- Defect: `u2ec_publish_pidfile()` had an unbounded EINTR retry loop around `write()`, so repeated signals could indefinitely delay U2EC startup.
- Production adds an injectable write adapter and an eight-consecutive-interruption budget. The ninth consecutive EINTR returns failure with errno preserved; a positive short write resets the budget. The existing public entry point remains unchanged.
- New regression injects nine EINTRs and verifies bounded failure plus an empty truncated PID file, then injects eight EINTRs, one-byte write progress and another eight EINTRs and verifies complete PID publication.
- Files: `trunk/user/u2ec/src/u2ec_pidfile_policy.h`, `trunk/user/u2ec/src/tests/u2ec_socket_io_policy_test.c`, `scripts/check_u2ec_socket_io.py`. Existing `.github/workflows/u2ec-socket-io-stability.yml` compiles/runs the GNU89/Werror ASan/UBSan fixture and static checker. New PID change is pending exact-SHA CI; no local compile or physical-router runtime result claimed.
## Verification boundary

- Exact SHA `4e26e15e27e9afacc232d2903963227be97b81d6`: U2EC bounded FIFO/TCP/select stability #46384713893 PASS, including GNU89/Werror ASan/UBSan compile/runtime and static checker; AI handoff #46384713976 PASS; 802.1x #46384713853 PASS; NFQUEUE #46384713943 PASS; MiniUPnP select #46384713841 PASS; MiniUPnP UDP #46384713889 PASS.
- The new U2EC PID-file write bounded-EINTR fix is based on `4e26e15e27e9afacc232d2903963227be97b81d6`; its exact-SHA U2EC and AI handoff runs are pending.
- XY-C1 #46384353707 was still in progress on older source SHA `15d653d11a198dbd4203f85ce43095afa265f3e6`; do not attach it to any descendant SHA without a separately confirmed run.
- Samba predecessor `90f19afd80a7efe684630eff4ea0dcf4cfaa6544`: Samba #46382244198, NVRAM audit #46382244171 and XY-C1 Build/TRX/artifact #46382244139 PASS.
- Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. No physical-router L4 result is claimed.
## Exact first action for the next GPT

1. Fetch live main and inspect exact-head U2EC PID-file regression and AI handoff Actions. Require both the GNU89/Werror ASan/UBSan test binary and static checker to PASS on the same SHA; inspect job logs on failure.
2. Confirm bounded nine-EINTR failure and retry-budget reset after positive short-write progress; do not claim local or router runtime verification without evidence.
3. Continue another independent userland reliability/security fix while unrelated Actions are pending; keep the backup branch frozen.
## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST perform a handoff checkpoint before ending. Inspect the live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Mandatory end-of-session handoff checkpoint

Every session MUST perform a handoff checkpoint before ending and leave an accurate first action for the next GPT. If the current handoff remains accurate, leave it untouched; do not create a no-op commit merely to synchronize SHA strings.
