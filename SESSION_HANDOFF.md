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

The +18 publisher rollback-fsync regression has passed its compiled host-test step, and the XUPnP + HTTPD source-contract repairs are now in the exact-head CI workflow. The DNSMasq lifecycle workflow then reached the broader "Verify daemon start postconditions and RC exit status propagation" contract and failed in the embedded checker at Python line 344: its `rindex()` searched for the literal characters `\\n` between `static inline int` and the function name, while the C helper contains an actual newline. This is a checker string-escaping defect, not a source or test failure.

This slice changes that lookup to search for the unique function name `dnsmasq_file_publish_set_with_ops(`, then passes the returned offset to the existing brace-aware `function_body()` helper. No production source or test fixture changes.

## Verification boundary

- Previous exact SHA `a9a04c065b38d645385bc13e67443772d5cf2666` had DNSMasq lifecycle #46327219237 PASS, AI handoff #46327219268 PASS, Process inventory #46327219378 PASS, Process lifecycle #46327219352 PASS and XY-C1 #46327219359 PASS including build/TRX/artifact. This evidence is bound to that source SHA only; physical L4 remains NOT VERIFIED.
- Exact SHA `be69beb9607aad382a0efad3e386ca56220c7842`: compiled DNSMasq staged-file regression including the +18 rollback-fsync retry test PASS, but DNSMasq later failed the stale XUPnP checker; HTTPD failed the matching stale DNSMasq source contract. AI handoff #46331056751, Process inventory #46331056784, Process lifecycle #46331056758, 802.1x #46331056676, MiniUPnP UDP #46331056685, select #46331056693 and NFQUEUE #46331056699 PASS. XY-C1 #46331056630 and NVRAM #46331056647 need their final exact-SHA conclusion checked before claiming status.
- Exact SHA `2686dc144227286a807658c38ed6abb404c0fd3b`: AI handoff #46331306074, HTTPD #46331306017, 802.1x #46331306082, MiniUPnP select #46331305958, NFQUEUE #46331306156 and UDP #46331306079 PASS. DNSMasq lifecycle #46331305980 failed in the embedded daemon-start source contract at Python line 344 because `rindex()` searched for a literal backslash-n sequence rather than the C function's newline.
- This slice only corrects the embedded workflow source-contract lookup and records the exact failure. No local checkout/toolchain is available. Exact-head DNSMasq and all other triggered Actions must be polled after this commit; no firmware or router result is inferred.
- No physical XY-C1 router/runtime validation is available; L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-head DNSMasq lifecycle and other Actions for the newline-lookup correction. The DNSMasq workflow must pass both the XUPnP rollback contract and the full daemon-start/RC status contract; repair any new failure from its exact log.
2. Poll the previously pending exact-SHA XY-C1 and NVRAM runs on `be69beb9607aad382a0efad3e386ca56220c7842`; keep results attached to that SHA and do not transfer them to current main.
3. Once the DNSMasq contract is green, resume the open WAN IPv6 route / BusyBox DHCP callback transition work or another P1 item across Padavan userland. Do not repeat the already covered DHCP snapshot rollback, retry, cleanup, resolver, static-ARP or XUPnP checker work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

## Mandatory end-of-session handoff checkpoint

Every session MUST inspect the live repository state, including the source/test/build baseline, current branch tip, relevant exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.
