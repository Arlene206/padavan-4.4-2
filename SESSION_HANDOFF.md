# Current resume checkpoint — 2026-11-30

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; next source update is based on `main` SHA `97420581a0698b5486e3356ec2747825599697e8`. The source baseline includes the shared POSIX file-lock fix at `fc8ec40c4bf600b122ad40a61798d12ee2f7e9ec`.
- Startup protocol and handoff were restored once. Backup `backup/pre-plugin-overhaul-2026-11-14` remains read-only at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- PR #1 remains closed/unmerged; its CA trust-store and secret-safe HMAC changes are already on main. Do not reopen or re-port it.
- No local firmware checkout/MIPS toolchain is available. Exact-SHA Actions are authoritative for host/firmware verification; physical router L4 remains unverified.

## Completed milestones

- WSDD2 bounded signal wakeup: production SHA `b94f924a584ce81f217b5680d8ce9c03e9073ba6`; fixture follow-up `05818813abab1246f2f3c5c876f8feda9c05448d` added missing `<stddef.h>`. Corrected wakeup #46437431373, Process #46437431507, NVRAM #46437431554 and AI docs #46437431622 passed. XY-C1 #46437431751 on the fixture/docs-only correction correctly skipped Build/TRX/artifact because no firmware source changed.
- Ralink IAPP signal-safe termination source SHA `53d9a36f551073c7a8d6bb9b216284c430b4ccac`: signal regression #46442304858, Process inventory #46442304802, IAPP lifecycle #46442304951, 802.1x #46442305105, MiniUPnP UDP #46442305071 and select #46442304818 passed. AI handoff heading correction `8941c7f66848bb28f4f06f7ba89ac8f995941d35` passed AI docs #46442644837 and related MiniUPnP/802.1x workflows #46442644510, #46442644615, #46442644716 and #46442644665.
- Shared POSIX file-lock source SHA `fc8ec40c4bf600b122ad40a61798d12ee2f7e9ec`: dedicated GNU89/Werror/ASan/UBSan regression #46443620309 PASS; Process inventory #46443620379, MiniUPnP UDP #46443620246, select #46443620134, NFQUEUE #46443620399 and 802.1x #46443620376 PASS.
- The source regression verifies 128 same-process reentries do not grow FD count, stale same-PID marker text does not block a free lock, and a forked child waits for the parent's kernel record lock. PID file content is now diagnostic, while `F_SETLKW` remains the interprocess authority.
- AI docs #46443620270 initially failed because roadmap size was 131,326 bytes against a 131,072-byte hard limit. The new row and priority bullet were shortened to restore margin; this follow-up is a documentation-size correction, not a production-source change.
- XY-C1 #46443620321 was still in progress at the last poll before Build/TRX/artifact; NVRAM #46443620364 and Process umbrella #46443620237 were also still running. These are exact source SHA statuses only. Re-check before claiming L3.

## Active task

- Fix unaligned typed access to untrusted networkmap packet receive storage. The ARP, ASUS IBOX discovery and NBNS paths used plain character arrays then cast them to structs requiring 2- or 4-byte alignment; C does not guarantee that alignment for character arrays, and strict-alignment MIPS targets can fault.
- Add union-backed receive buffers aligned by ARP_HEADER, IBOX_COMM_PKT_RES and NBNS_RESPONSE, preserving 64-byte ARP and 512-byte discovery capacities. A GNU89/Werror ASan/UBSan test checks each union member's actual alignment and capacity; the source checker locks all production receive/cast call sites.
- Changed paths: `trunk/user/networkmap/src/networkmap.c`, `trunk/user/networkmap/src/function.c`, new `trunk/user/networkmap/src/networkmap_packet_buffer_policy.h`, new `trunk/user/networkmap/src/tests/networkmap_packet_buffer_policy.c`, `scripts/check_networkmap_signals.py`, `.github/workflows/networkmap-signal-stability.yml`, `dev_log.md`, `REFACTOR_ROADMAP.md`, and this handoff.

## Verification boundary

- Shared POSIX file-lock source SHA `fc8ec40c4bf600b122ad40a61798d12ee2f7e9ec`: dedicated GNU89/Werror/ASan/UBSan regression #46443620309 PASS; Process inventory #46443620379, 802.1x #46443620376, MiniUPnP UDP #46443620246, select #46443620134 and NFQUEUE #46443620399 PASS. XY-C1 #46443620321 remains IN_PROGRESS before Build/TRX/artifact; NVRAM #46443620364 and Process umbrella #46443620237 were still running at last poll. No L3 claim yet.
- Roadmap-size correction SHA `97420581a0698b5486e3356ec2747825599697e8` restored REFACTOR_ROADMAP.md below the 131072-byte hard cap; AI handoff check #46444109747 PASS. This correction changed documentation only.
- Ralink IAPP source SHA `53d9a36f551073c7a8d6bb9b216284c430b4ccac`: signal-safe termination #46442304858, Process #46442304802, IAPP lifecycle plus optional XY-C1 MIPS event-log compile #46442304951, 802.1x #46442305105, MiniUPnP UDP #46442305071 and select #46442304818 PASS. XY-C1 #46442304960 was still IN_PROGRESS at last inspection.
- New networkmap alignment regression and exact-head Process/AI/XY-C1 checks are pending on the resulting source commit. Require same-SHA Build XY-C1, Verify TRX output and artifact upload before claiming L3. No local compile or physical-router L4 is claimed.

## Exact first action for the next GPT

Inspect Actions for the networkmap alignment commit: require the GNU89/Werror ASan/UBSan alignment/capacity regression and networkmap source contract to pass; inspect Process inventory, AI handoff and shared POSIX lock checks; then require XY-C1 Build, TRX verification and artifact upload to PASS on that exact SHA. Diagnose any FAIL before declaring the slice validated, and continue another independent userland stability/security fix while unrelated Actions are pending.

## Mandatory handoff checkpoint

The checkpoint is mandatory; preserve the verified historical milestone ledger below and do not create no-op documentation commits.

---

# Cross-session execution mandate

Continue the same implementation stream: implement a focused source fix, add regression coverage, verify complete diffs, and create one atomic main commit per logical slice directly on `main`. For multi-file changes, create all blobs, one complete tree based on the current main tree, one commit parented to the exact main SHA, then advance main with `force:false` and `expected_sha`. Never force-push, create development branches, or use PRs.

For each resulting SHA, inspect corresponding Actions. PASS continues, FAIL is diagnosed and fixed, PENDING does not block independent work. Before context exhaustion, finish a safe slice and leave an accurate checkpoint. Do not repeat completed audits.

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
- a9a04c065b38d645385bc13e67443772d5cf2666: static-ARP rollback validates the saved snapshot and attempts every previous binding while retaining successful restores. Exact DNSMasq lifecycle #46327219237, AI handoff #46327219268, Process inventory #46327219378, Process regression #46327219352 and XY-C1 #46327219359 PASS. XY-C1 Build, TRX verification and artifact upload all PASS on this exact SHA; L4 remains NOT VERIFIED.## Historical task record — superseded by the active checkpoint above

### Networkmap AF_PACKET bind errno propagation

- Parent main SHA: 132e3da6c9208cc4c5de97f0debefc0001cf29f6.
- iface_bind() queried SO_ERROR correctly but discarded a positive optval error and returned -2 without setting errno. Its caller create_socket() then captured stale errno instead of the kernel's actual socket failure.
- The new networkmap_arp_socket_error_status() validates the getsockopt output length, maps positive SO_ERROR values directly to errno, and maps malformed/negative values to EPROTO/EIO. The link-address rejection also reports EAFNOSUPPORT.
- Regression coverage is in networkmap_arp_policy.c and runs through the existing GNU89/Werror/ASan/UBSan Networkmap workflow. check_networkmap_signals.py pins both production call sites and policy semantics.
- Exact current-SHA Networkmap, AI handoff and same-source XY-C1 Build/TRX/artifact results remain pending at commit creation.

## Verification boundary

- Exact parent main SHA 132e3da6c9208cc4c5de97f0debefc0001cf29f6: LPRng #46391682563, AI handoff #46391682520, 802.1x #46391682636, MiniUPnP UDP #46391682631, select #46391682555 and NFQUEUE #46391682551 PASS.
- Networkmap predecessor source validation #46388827865 and AI handoff #46388827887 passed on dd2626a501ae12cb763d37d9e87692adebf25c4d; this source slice adds a new bind-error policy and is not verified until its own exact-head workflow passes.
- XY-C1 run #46391213410 was last observed at Cross-build in progress for product-source SHA ff59d55a167f173b709320d2fff4cf84a2b22ad6; TRX/artifact were not confirmed. It is not a current full-SHA verification result.
- Require Build, TRX verification and artifact upload all to PASS on the same production-source SHA before claiming firmware L3. No router/USB printer hardware L4 result is claimed.
- Frozen backup remains 72f4f157a084f8184b9597ca5bf334b8080e5807.

## Historical first-action record — superseded by the active checkpoint above

1. Fetch live main; inspect this commit's exact-SHA Networkmap workflow and AI handoff documentation check. Diagnose any failed step from its job log.
2. Poll the XY-C1 run on the matching production-source SHA; require Build, TRX verification and artifact upload all PASS before claiming L3.
3. Continue an independent userland stability/security source slice without waiting on PENDING checks.
4. Keep the frozen backup branch unchanged.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST perform a handoff checkpoint before ending. Inspect the live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Mandatory end-of-session handoff checkpoint

Every session MUST perform a handoff checkpoint before ending and leave an accurate first action for the next GPT. If the current handoff remains accurate, leave it untouched; do not create a no-op commit merely to synchronize SHA strings.
