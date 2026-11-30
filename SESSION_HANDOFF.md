# Current continuation checkpoint — 2026-11-29

## Repository state

- Repository: Arlene206/padavan-4.4-2; authorized development branch: main.
- Current main parent for the checker/CI contract correction: daabe8d786bb6f46a1f23308c694f1332b2f982c. Current product-source baseline includes the manual resolver rollback from cf480ad55f5a67a4c248d66342ed2f82bc91286e and the DHCP deconfig/static-gateway resolver gate from 9ecc97824c72e0e6bcf940568ef8a3194ae20aac. Fetch live main before every write.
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

## Active task

lan_up_manual() used plain dnsmasq_file_publish() for /etc/resolv.conf. The helper atomically renames the staged file, then fsyncs the parent directory. If that directory fsync fails, it returns an error after the new resolver is already visible; the caller reported failure without restoring the previous resolver. The code now uses dnsmasq_file_publish_with_rollback(), retaining a hard-link snapshot and restoring the previous destination (or removing a previously absent destination) if a post-rename durability failure is reported. Both rollback-incomplete and committed-but-backup-cleanup-incomplete conditions retain and log the recovery path.

The source contract extends scripts/check_manual_lan_resolver_route.py, and dnsmasq-lifecycle.yml independently checks the manual call site against dnsmasq_file_publish_with_rollback(), including the retained recovery snapshot and status output. The existing dnsmasq_file.c regression injects a late post-rename failure and verifies that the prior destination is restored. The roadmap's atomic manual LAN resolver publication backlog item is closed. The current commit repairs the two stale CI contracts without changing product-source behavior.

## Verification boundary

- The shared late-rename rollback fixture exists and is wired into dnsmasq-lifecycle.yml; the manual-call-site contract runs in manual-lan-resolver-route.yml. On exact SHA daabe8d, route #46326593590 failed because the checker searched for a closing quote immediately after a diagnostic phrase that continues with '(status=...)'; this correction searches the stable phrase without the quote. AI docs #46326593523 failed because the handoff used '## Cross-session execution contract' instead of the exact required '# Cross-session execution mandate'; this correction restores the validator's required heading. On source SHA 9ecc978, DNSMasq lifecycle #46326467095 failed at inline Python line 180 because its LAN contract still expected dnsmasq_file_publish(); the new contract requires dnsmasq_file_publish_with_rollback() and verifies the recovery snapshot/status arguments. Matching-source XY-C1 #46326467117 was still IN_PROGRESS at last check. Exact XY-C1 run #46326593619 on daabe8 completed SUCCESS but its Build XY-C1, TRX verification and artifact upload steps were SKIPPED because this docs/checker-only commit did not change a firmware input; it is not L3 build evidence.
- On the tree-equivalent preceding SHA dbe054d, WAN DHCP callback #46325986520, Process inventory #46325986532 and AI handoff #46325986551 PASS; XY-C1 #46325986518 was still running. Exact SHA 78d1443 had path-detector failures (#46325853424, #46325853435) caused by duplicate net_lan.c registration; the following dbe054d correction removes the duplicate and the WAN callback rerun passes.
- Matching-source XY-C1 MIPS Build/TRX/artifact is mandatory for net_lan.c changes. No result from an older SHA is transferable; no L4 hardware test is claimed.
- Full product firmware and physical router state are not validated by host-only regression results.

## Exact first action for the next GPT

1. Inspect exact push-triggered Actions for this checker/workflow/handoff correction. Require manual resolver route regression, DNSMasq lifecycle/helper regression, AI handoff, Process inventory and relevant networking regressions to PASS. Matching-source XY-C1 run #46326467117 on 9ecc978 must finish Build/TRX/artifact before L3 is claimed; #46326593619 on daabe8 skipped those expensive steps.
2. Continue the next unclosed LAN/DHCP P1 task: audit static-ARP reverse rollback (arpbind_apply_ethers_snapshot() and dnsmasq_static_host_restore_previous() call path) for a concrete case where a side effect fails and later rollback is not attempted or status is lost. Reproduce with a focused fake-ops regression before changing production code. DNSMasq line-180 and route checker failures above are test-contract mismatches, not a reason to relax production rollback guarantees.
3. Remaining roadmap work includes three-file DHCP rollback, strict lease validation, static-ARP reverse rollback and retryable stage/backup cleanup. Do not repeat the manual LAN resolver fix, route failure gate, completed NVRAM boundary audit, DDNS fix or wireless restart marker recovery.
4. Tie every firmware result to the exact source SHA and leave L4 unverified absent physical device validation.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

## Mandatory end-of-session handoff checkpoint

Every session MUST inspect the live repository state, including the source/test/build baseline, current branch tip, relevant exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.
