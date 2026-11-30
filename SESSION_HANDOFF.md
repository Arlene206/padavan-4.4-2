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

Parent 37120b2b3aa307fc804b40f2c547033e78f723ef confirms the native WAN IPv6 route-ownership unit/integration workflow PASS (#46332657407), but the test-only checker repair at 37120b2b3aa307fc804b40f2c547033e78f723ef exposed three remaining stale assertions:
- scripts/check_modem_wan_start_status.py matched a route deletion command as a single unbroken string even though the production call deliberately splits arguments over lines.
- wan-dhcp-callback-stability.yml retained a first operation list that expected native route adds directly inside WAN6_NATIVE_CHECK(eval(...)), although they are now checked via the attempt-ownership helper.
- wan-route-status.yml still asserted direct native default route add source text rather than checking the ownership helper and route-kind values.

The current slice only repairs those test contracts. It does not modify product source. The shared checker now compacts whitespace before matching all three exact delete argv forms. The callback and route workflow assertions verify exactly three ownership-note operations and the static-gateway/static-default/DHCP-fallback route kinds.

A possible new DHCPv6 lifetime-refresh-on-retry issue was spotted while surveying BusyBox IA retries, but it is not yet established; it must be confirmed against update_ia() / update_prefix6() timer and first-seen semantics before any source edit. Existing IA_NA ownership, IA_PD partial retry and retryable prefix-removal state already exist and must not be duplicated.

## Verification boundary

- Exact product-source baseline SHA 4e6e804709a59ab222909a11b0b862efcff1087e: XY-C1 #46330544680 PASS including Build, TRX and artifact upload. The native WAN IPv6 source change faeeb4f34530545609e781c6150e97bfd5e70ca3 has its dedicated host regression PASS (#46332657407), but no XY-C1 Build/TRX result is established for it yet.
- Parent faeeb4f34530545609e781c6150e97bfd5e70ca3 exact Actions: native WAN IPv6 route rollback #46332657407 PASS; DHCPv6 IA publication #46332657295, DHCPv6 config durability #46332657403, WAN IPv6 static DNS #46332657416, WAN 6rd #46332657293, IPv6 service type #46332657296, HTTPD auth/security #46332657350, MiniUPnP select #46332657291, UDP #46332657303, NFQUEUE #46332657277, 802.1x #46332657316, AI docs #46332657448, Process inventory #46332657691 and NVRAM transaction boundary #46332657411 PASS.
- Exact SHA faeeb4f34530545609e781c6150e97bfd5e70ca3 checker failures #46332657396 WAN route, #46332657325 WAN callback, #46332657438 Process regression and #46332657455 XY-C1 were due stale broad rollback assertions.
- Exact SHA 37120b2b3aa307fc804b40f2c547033e78f723ef: MiniUPnP NFQUEUE #46333180372, UDP #46333180360, select #46333180371, 802.1x #46333180374 and AI docs #46333180472 PASS. Checker failures: Process #46333180387, USB modem #46333180438, Firewall #46333180541, WAN route #46333180450, WAN callback #46333180646 and XY-C1 #46333180437. The first three/Process/XY shared checker errors were whitespace-fragile matching in the new exact-route-delete assertion; WAN callback additionally had a missed old direct-add assertion at its first native-operation list; WAN route additionally had a stale direct-add assertion. XY-C1 Build/TRX/artifact again did NOT run because the host checker failed.
- This checker-only follow-up commit and matching-SHA reruns are pending at commit creation. No source/build/L4 status is inferred. Physical router WAN/DHCPv6 L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main, then check exact-SHA actions for the checker-only repair: shared modem startup checker (and its USB/firewall/process/XY consumers), WAN DHCP callback, WAN route status, AI docs and XY-C1 host/build/TRX/artifact stages. Do not conflate skipped firmware steps with failures.
2. If green, verify WAN native route source contracts are now exact; then resume the candidate DHCPv6 reply retry/lifetime investigation by tracing update_ia() and update_prefix6() across partial kernel failure and delayed callback retry. Only implement if it provably resets original reply lifetime/T1 or prefix timestamps.
3. Keep backup read-only, small atomic commits, expected-SHA main updates and exact SHA Action checks. Keep physical WAN L4 marked NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

## Mandatory end-of-session handoff checkpoint

Every session MUST inspect the live repository state, including the source/test/build baseline, current branch tip, relevant exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.
