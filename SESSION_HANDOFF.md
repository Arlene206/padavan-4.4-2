# Current continuation checkpoint — 2026-11-29

## Current repository state

- Repository: Arlene206/padavan-4.4-2; authorized development branch: main.
- Current main before this checker-repair slice: `faeeb4f34530545609e781c6150e97bfd5e70ca3`; this includes native WAN IPv6 route ownership rollback. Fetch live main before every write. Earlier resolver/ARP milestones remain historical and are listed below.
- Frozen archive backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807, read-only.
- Recent main work added a manual LAN gateway-route failure gate (78d1443ccf49716fa617225f9ed412592e002503) and corrected duplicate XY-C1 net_lan.c path registration.
- The latest preceding checkpoint 078ad763edcc5b21735c09b993e79c1e4e94dd14 has the same Git tree c889cf8a72decd49ad56ec2449965dc6efd3eced as dbe054d231bc5eeb094b12625759d3e16b242149.

# Cross-session execution mandate

Continue one implementation stream. The loop is source fix, focused regression, one atomic main commit, non-forced expected-SHA update, then exact-SHA Actions. PASS continues; FAIL is diagnosed and fixed; PENDING permits other independent work. Do not wait idly, repeat completed audits, weaken tests, or manufacture no-op commits.

Every multi-file task creates all blobs, one complete tree, one commit with latest main as parent, then updates main with force:false and expected_sha. Never publish per-file intermediate commits. Keep product-source changes in the XY-C1 firmware-input gate. Before context exhaustion, finish a safe slice and update this handoff with exact SHA, tests, Actions and next action.

## Verified source milestones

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
- a9a04c065b38d645385bc13e67443772d5cf2666: static-ARP rollback validates the saved snapshot and attempts every previous binding while retaining successful restores. Exact DNSMasq lifecycle #46327219237, AI handoff #46327219268, Process inventory #46327219378, Process regression #46327219352 and XY-C1 #46327219359 PASS. XY-C1 Build, TRX verification and artifact upload all PASS on this exact SHA; L4 remains NOT VERIFIED.

## Active task

The checker-only repair SHA 80b1fb7589fb4a45ab40e6589e40f9ebff36384a is partially validated. Exact-SHA WAN route status #46333620951 PASS, USB modem identity #46333621007 PASS, Firewall Startup #46333620897 PASS, Process inventory regression #46333620910 and XY-C1 #46333621079 were still running at the last poll. AI handoff #46333620902, MiniUPnP select #46333620874, NFQUEUE #46333620956, UDP #46333620935 and 802.1x #46333620915 PASS. WAN DHCP callback #46333620920 FAILs only on the second embedded source-contract list: it expected the static address addition to be syntactically nested as WAN6_NATIVE_CHECK(eval(...)). Production correctly stores the eval result, marks address ownership on status 0, then passes that status through WAN6_NATIVE_CHECK. The checker must assert this result-gating shape instead of demanding a different syntax.

This tiny slice changes only that callback assertion. The ownership-aware native route checks and exact static address rollback remain unchanged. No product source change is included.

## Verification boundary

- Exact source SHA faeeb4f34530545609e781c6150e97bfd5e70ca3: dedicated native WAN IPv6 route rollback #46332657407 PASS. Prior XY-C1 Build/TRX/artifact pass #46330544680 was on 4e6e804709a59ab222909a11b0b862efcff1087e only; do not transfer it.
- Exact checker SHA 37120b2b3aa307fc804b40f2c547033e78f723ef had stale shared-delete matching and old direct native route-add assertions; these were corrected in 80b1fb7589fb4a45ab40e6589e40f9ebff36384a.
- Exact SHA 80b1fb7589fb4a45ab40e6589e40f9ebff36384a: WAN route status #46333620951 PASS, USB modem identity #46333621007 PASS, Firewall Startup #46333620897 PASS, AI docs #46333620902 PASS, MiniUPnP select #46333620874 PASS, NFQUEUE #46333620956 PASS, UDP #46333620935 PASS and 802.1x #46333620915 PASS. WAN callback #46333620920 FAIL is isolated to a stale static-address status-gating string check; Process inventory #46333620910 and XY-C1 #46333621079 were still running at last poll. This change only repairs the callback assertion. Exact run for this follow-up: pending at commit creation.
- The XY-C1 Build, TRX check and artifact upload stages for SHA 80b1fb... must be inspected individually before claiming anything; the host test may have stopped before build.
- No physical router WAN/DHCPv6 L4 validation. Mark L4 NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and exact-SHA runs for the callback contract repair. Inspect Process inventory and XY-C1 run 46333621079 on its prior SHA for terminal status and Build/TRX/artifact step outcomes; then inspect all exact follow-up checks.
2. Once green, trace DHCPv6 Reply replay in update_ia()/update_prefix6(): a failed local publication or delayed configuration script can replay the same Reply and currently resets prefix updatetime_ms, valid-lifetime timers and IA T1/T2. Confirm how to key a reply attempt using its XID and preserve original monotonic receipt time through partial failures; add a host regression before source edits.
3. Preserve backup branch read-only and continue small atomic main commits with expected SHA updates. Physical WAN L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

## Mandatory end-of-session handoff checkpoint

Every session MUST inspect the live repository state, including the source/test/build baseline, current branch tip, relevant exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.
