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

The +18 fsync test correction now passes its first two Actions: the exact-SHA DNSMasq workflow completed the SmartDNS saved-state checks and the compiled DNSMasq staged-file cleanup regression, including the injected rollback-fsync retry test. Its next step failed only because scripts/check_xupnpd_config_pair.py still asserted the old manual "while (published > 0)" plus dnsmasq_file_backup_restore loop, which the stateful snapshot restore helper intentionally replaced. The HTTPD umbrella's embedded DNSMasq source-contract check had the same stale assumption.

This slice updates both CI source contracts to validate the new per-member restore-state initialization, bounded retry helper, preserved snapshots on incomplete rollback, and the +18 injected fsync regression. Production code and the compiled regression are unchanged in this slice.

## Verification boundary

- Previous exact SHA `a9a04c065b38d645385bc13e67443772d5cf2666` is validated: DNSMasq lifecycle #46327219237 PASS, AI handoff #46327219268 PASS, Process inventory #46327219378 PASS, Process lifecycle regression #46327219352 PASS and XY-C1 #46327219359 PASS including production-input detection, firmware build, TRX verification and artifact upload. That L3 evidence belongs to the prior product-source SHA only; physical router L4 remains NOT VERIFIED.
- Exact SHA `7ce4693026d1ce365e77d0951b40bf4492f2aac9`: DNSMasq #46329364748 PASS, AI handoff #46329364734 PASS, Process lifecycle #46329364749 PASS and inventory #46329364788 PASS. XY-C1 #46329364810 and NVRAM audit #46329364805 were IN_PROGRESS at last observation.
- Exact SHA `0ac4cbc0ae3e533587ef761a508b948154ffd7bc`: DNSMasq #46329972786 PASS, AI handoff #46329972750 PASS, Process lifecycle #46329972613 PASS, Process inventory #46329972777 PASS and NVRAM audit #46329972669 PASS. XY-C1 #46329972883 had production-input detection PASS but Build was IN_PROGRESS at last observation.
- Exact SHA `4e6e804709a59ab222909a11b0b862efcff1087e`: AI handoff #46330544636 PASS and Process inventory #46330544662 PASS. DNSMasq #46330544666 and Process lifecycle #46330544641 failed at the +14 fsync test count.
- Exact SHA `6e7dc329b4d2fd4673f7fd1ada40f57376404cb6`: DNSMasq #46330833996 failed at the +16 fsync test count; HTTPD #46330834223 was still being diagnosed. AI handoff #46330834225 and Process inventory #46330834217 PASS; MiniUPnP NFQUEUE #46330833999, UDP receive #46330834043, select-FD #46330834215 and 802.1x #46330834023 PASS. Process lifecycle #46330834216, NVRAM #46330834205 and XY-C1 #46330833984 were IN_PROGRESS at last poll.
- Exact SHA `be69beb9607aad382a0efad3e386ca56220c7842`: the first DNSMasq build/host regression step (including the +18 rollback-fsync test) PASS; DNSMasq lifecycle #46331056658 then failed at the XUPnP contract checker because it expected the removed manual rollback loop. HTTPD #46331056668 failed in its generated-file trust-boundary check for the same stale assumption. AI handoff #46331056751 PASS; Process inventory #46331056784 PASS; 802.1x #46331056676 PASS. Process lifecycle #46331056758, XY-C1 #46331056630 and NVRAM #46331056647 were IN_PROGRESS at last observation; MiniUPnP UDP/select/NFQUEUE runs were queued.
- This slice updates only CI source assertions and handoff/log. The +18 compiled regression has passed on exact SHA be69; no local build is claimed. The publisher rollback logic still requires a full green exact-head DNSMasq and process-lifecycle run.
- The two-attempt rollback state is stack-local. Persistent repeated fsync errors remain fail-closed and preserve any still-present rollback link; there is no persistent cross-invocation queue. No physical XY-C1 router/runtime validation exists; L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and inspect exact push-triggered DNSMasq and HTTPD Actions for this source-contract update. Require XUPnP publisher checker and HTTPD's generated-file trust-boundary checker to pass; inspect any remaining failure from its exact log. Also finish Process lifecycle, NVRAM and XY-C1 Build/TRX/artifact status for the previous SHA without transferring old results.
2. Once the stateful publisher rollback checks are green, resume the next open P1 reliability/security issue in `REFACTOR_ROADMAP.md` across Padavan userland. Do not restart the already-covered DNSMasq lease path checks or repeat snapshot-set restore/cleanup/ARP work unless a new regression demonstrates a new defect.
3. Keep exact-source XY-C1 evidence separate from host tests and leave L4 unverified without hardware.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

## Mandatory end-of-session handoff checkpoint

Every session MUST inspect the live repository state, including the source/test/build baseline, current branch tip, relevant exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.
