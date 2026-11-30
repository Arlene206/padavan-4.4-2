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

At parent main SHA `faeeb4f34530545609e781c6150e97bfd5e70ca3`, the native WAN IPv6 route-ownership fix is committed. Its dedicated exact-SHA regression #46332657407 PASS (GNU89 ASan/UBSan policy test and production integration checker). The exact-SHA Actions exposed a follow-on governance/test drift: #46332657396 WAN route status, #46332657325 WAN DHCP callback, #46332657438 Process inventory/lifecycle regression and #46332657455 XY-C1 Firmware Validation failed before Build XY-C1 because `scripts/check_modem_wan_start_status.py` and inline assertions in `wan-dhcp-callback-stability.yml` still required the old broad interface route/neighbor/address flush. These checks did not represent a product-source build failure; XY-C1 Build/TRX/artifact steps were skipped after the stale source contract aborted host validation.

This commit updates those contracts to require successful-add ownership tracking, exact route deletion, reverse-order cleanup and exact static-address removal; it forbids broad route/neighbor/address deletion in native startup failure handling. It also adds the new header and regression test to callback/route workflow path filters and checks their path contracts. No product source is changed in this checker repair.

The active BusyBox DHCPv6 callback review has so far confirmed that IA_NA retries track address ownership, IA_PD retries reconcile only missing downstream interfaces, and failed prefix deletions remain tracked/retryable. No new DHCPv6 product defect has been established yet; do not duplicate these existing idempotence fixes.

## Verification boundary

- Exact source SHA `4e6e804709a59ab222909a11b0b862efcff1087e`: XY-C1 #46330544680 PASS including Build, TRX and artifact upload. Later source additions through `faeeb4f34530545609e781c6150e97bfd5e70ca3` require their own exact-SHA build evidence.
- Parent SHA `faeeb4f34530545609e781c6150e97bfd5e70ca3`: native WAN IPv6 route rollback #46332657407 PASS. DHCPv6 IA publication #46332657295, DHCPv6 client configuration durability #46332657403, WAN IPv6 static DNS #46332657416, WAN 6rd #46332657293, IPv6 service-type #46332657296, HTTPD auth/security #46332657350, MiniUPnP select #46332657291, UDP framing #46332657303, NFQUEUE #46332657277, 802.1x #46332657316, AI handoff #46332657448 and process lifecycle inventory #46332657691 PASS.
- Parent SHA `faeeb4f34530545609e781c6150e97bfd5e70ca3` FAIL: WAN route status #46332657396, WAN DHCP callback #46332657325, Process inventory/lifecycle regression #46332657438, XY-C1 Validation #46332657455. All four were traced to stale source-contract assertions that expected the old broad native route/neighbor/address rollback. The native route-specific unit/integration workflow itself passed. XY-C1 Build, TRX verification and artifact upload were skipped after host checker failure; do not record these as firmware build failures or passes.
- NVRAM transaction boundary #46332657411 was still in progress at last poll; recheck before finalizing. New checker-repair SHA and its exact-SHA reruns are pending at commit creation.
- Native rollback now deletes only routes successfully added by the current attempt, in reverse order; add failure such as EEXIST never grants permission to delete an existing route. Static address rollback deletes only the address added by the current attempt. Native startup still intentionally clears prior static IPv6 addresses before replacing them; no reversibility claim is made for that pre-publication clear.
- No physical router WAN/DHCPv6 L4 validation has been performed. Mark L4 NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and enumerate Actions for the exact checker-repair commit. Confirm `check_modem_wan_start_status.py`, WAN DHCP callback, WAN route status, Process inventory/lifecycle regression, AI handoff, and XY-C1. For XY-C1 inspect Build, TRX and artifact steps separately; only record the result actually shown.
2. Diagnose any new FAIL from the exact job log; PASS continues. The NVRAM boundary Action #46332657411 on parent `faeeb4f34530545609e781c6150e97bfd5e70ca3` was in progress at the last poll and should be checked for its terminal result.
3. Continue cross-component stability work in BusyBox DHCPv6 only after the route-rollback validation is settled; existing IA_NA address ownership, IA_PD target reconciliation and retryable delete tracking have been reviewed and should not be reimplemented. Select a different concrete bug if no clear DHCPv6 defect emerges.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

## Mandatory end-of-session handoff checkpoint

Every session MUST inspect the live repository state, including the source/test/build baseline, current branch tip, relevant exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.
