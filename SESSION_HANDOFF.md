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

The exact-head DNSMasq workflow passed the earlier checks, including the compiled +18 publisher rollback-fsync regression, but then failed its daemon-start postcondition contract at embedded Python line 351. The recent checker update tried to parse the publisher function body by taking the last occurrence of `dnsmasq_file_publish_set_with_ops(`; that last occurrence is the public wrapper's call site, not the function definition, so the brace-aware parser returned the wrong body and its assertion failed.

This slice makes the contract check structural but location-independent: it verifies the retry helper and published-prefix state tracking exist in the helper header, without assuming the last textual occurrence is the function definition. Production C code and tests remain unchanged.

## Verification boundary

- Previous exact SHA `a9a04c065b38d645385bc13e67443772d5cf2666`: DNSMasq lifecycle #46327219237 PASS, AI handoff #46327219268 PASS, Process inventory #46327219378 PASS, Process lifecycle #46327219352 PASS and XY-C1 #46327219359 PASS including build/TRX/artifact. This evidence belongs only to that earlier source SHA; physical L4 remains NOT VERIFIED.
- Exact SHA `be69beb9607aad382a0efad3e386ca56220c7842`: compiled DNSMasq staged-file regression including the +18 rollback-fsync retry test PASS; DNSMasq later failed its stale XUPnP checker. HTTPD failed its matching stale source contract. AI handoff #46331056751, Process inventory #46331056784, Process lifecycle #46331056758, 802.1x #46331056676 and MiniUPnP UDP/select/NFQUEUE #46331056685/#46331056693/#46331056699 PASS. XY-C1 #46331056630 and NVRAM #46331056647 still require exact completion check.
- Exact SHA `2686dc144227286a807658c38ed6abb404c0fd3b`: AI handoff #46331306074, HTTPD #46331306017, 802.1x #46331306082, MiniUPnP select/NFQUEUE/UDP #46331305958/#46331306156/#46331306079 PASS. DNSMasq #46331305980 failed because the embedded source lookup used a literal backslash-n instead of a newline.
- Exact SHA `f900669852375b8f9165791cb82d74154633a29f`: AI handoff #46331516486, 802.1x #46331516427, MiniUPnP NFQUEUE #46331516385, UDP #46331516487 and bounds #46331516380 PASS. DNSMasq #46331516428 failed at embedded Python line 351 because the function-body lookup selected the wrapper call site instead of the function definition. Its compiled host test and publisher rollback-fsync regression had passed earlier in the job.
- This slice only changes the workflow checker and handoff/log. No local toolchain is available. Exact-head DNSMasq lifecycle must complete successfully after the contract correction; no firmware or router result is inferred.
- No physical XY-C1 router/runtime validation is available; L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and inspect the exact-head DNSMasq run for the location-independent source-contract fix. Confirm the whole workflow passes beyond the XUPnP and daemon-start checks; diagnose any further failure from the exact log.
2. Fetch the final exact-SHA results for XY-C1 and NVRAM on `be69beb9607aad382a0efad3e386ca56220c7842`; don't transfer outcomes to later commits.
3. After DNSMasq is green, resume the open WAN IPv6 route / BusyBox DHCP callback transition work or another P1 cross-userland issue. Do not repeat already covered DNSMasq snapshot rollback, cleanup retry, static-ARP, manual resolver, or XUPnP source-contract work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

## Mandatory end-of-session handoff checkpoint

Every session MUST inspect the live repository state, including the source/test/build baseline, current branch tip, relevant exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.
