# Current continuation checkpoint — 2026-11-29

## Current repository state

- Repository: Arlene206/padavan-4.4-2; authorized development branch: main.
- Current main SHA before the retryable DNSMasq snapshot rollback slice: a9a04c065b38d645385bc13e67443772d5cf2666. The production baseline includes the manual resolver rollback from cf480ad55f5a67a4c248d66342ed2f82bc91286e, the DHCP deconfig/static-gateway resolver gate from 9ecc97824c72e0e6bcf940568ef8a3194ae20aac, and best-effort static-ARP recovery from a9a04c065b38d645385bc13e67443772d5cf2666. Fetch live main before every write.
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

At parent main SHA `610d17c4badcddff889dcdf338f03815eddc841a`, the exact DNSMasq lifecycle checker repair is complete: #46332026744 PASS, with AI handoff #46332026740, MiniUPnP select #46332026818, NFQUEUE #46332026741, UDP framing #46332026843 and 802.1x #46332026762 also PASS. The preceding product source SHA `4e6e804709a59ab222909a11b0b862efcff1087e` passed XY-C1 Build, TRX verification and artifact upload (#46330544680); commits since then changed only tests/checkers and documentation.

Call-path review found that full WAN restarts execute `stop_wan()` before `start_wan()`; for native IPv6, the stop path calls `wan6_down()` after callbacks are fenced. Boot-time direct `start_wan()` has no prior runtime WAN route generation to clean. The concrete defect was instead in `wan6_up()` native failure rollback: setting `routes_touched` before the first route-add and then calling `clear_if_route6(wan_ifname)` could flush routes the current attempt never created, including pre-existing RA/default/connected routes after EEXIST or a later sysctl/DHCPv6 start failure. The former neighbor/address flushes were similarly wider than the rollback ownership.

This slice adds per-route ownership state for native static gateway/default and DHCP fallback routes, records ownership only after a successful add, and removes only the exact routes installed by the failing attempt in reverse order. Rollback attempts every owned route and keeps failed entries retryable in the helper state. A successfully added static address is removed by its exact address/prefix; no failure path flushes the interface's entire route, neighbor or address inventory. A GNU89 ASan/UBSan regression and production source-order contract cover EEXIST/pre-existing routes, mixed add success, reverse deletion, continued cleanup after error and retrying only failed cleanup. The change is committed as one complete tree; exact-SHA Actions and XY-C1 status are recorded below once complete.

## Verification boundary

- Prior exact source SHA `4e6e804709a59ab222909a11b0b862efcff1087e`: XY-C1 #46330544680 PASS including Build XY-C1, TRX verification and artifact upload. Later commits through `610d17c4badcddff889dcdf338f03815eddc841a` do not change product source.
- Parent SHA `610d17c4badcddff889dcdf338f03815eddc841a`: DNSMasq lifecycle #46332026744 PASS; AI handoff #46332026740, MiniUPnP select #46332026818, NFQUEUE #46332026741, UDP framing #46332026843 and 802.1x #46332026762 PASS. This confirms the stale DNSMasq rollback contract fix.
- Native WAN IPv6 route ownership regression, source integration checker and exact-SHA WAN/XY-C1 Actions for this commit: pending at commit creation. No MIPS Build/TRX/artifact or router result is inferred. Physical WAN/DHCPv6 L4 remains NOT VERIFIED.
- Route rollback is deliberately limited to routes with a successful add return from this attempt; an add failure such as EEXIST never grants permission to delete that route. Native startup still intentionally clears prior global IPv6 addresses before assigning the configured static address; this slice does not claim to make that pre-publication replacement reversible.

## Exact first action for the next GPT

1. Fetch live main and verify the exact-SHA native WAN IPv6 route rollback, WAN DHCP callback, AI handoff and XY-C1 Actions. If any source contract fails, inspect that exact job log; do not transfer statuses from the parent SHA.
2. Once green, continue the open BusyBox DHCPv6 callback live-transition investigation across DAD/RA and address/route publication; prefer another specific P1 reliability defect with a focused host regression.
3. Do not repeat the completed DNSMasq snapshot restore/discard/publisher retry, old stale checker contracts, or this native-route ownership test. Keep source SHA / Build / TRX / artifact / hardware L4 evidence separate.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

## Mandatory end-of-session handoff checkpoint

Every session MUST inspect the live repository state, including the source/test/build baseline, current branch tip, relevant exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.
