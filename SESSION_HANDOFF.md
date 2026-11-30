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

The lower-level three-output publisher `dnsmasq_file_publish_set_with_ops()` still rolled back published members with the old one-shot `dnsmasq_file_backup_restore()`. That helper clears a consumed backup pathname even when the post-rename directory fsync fails. The outer `dnsmasq_file_snapshot_set_restore()` retry state machine from the previous slice did not cover this publisher's own rollback path. A transient sync failure could therefore be reported as a rollback failure without retrying a sync that had a safe, already-restored destination; the original-present/originally-absent distinction was also lost to any attempted retry.

This slice initializes the same per-member present/absent state for the publisher's rollback set and adds a bounded two-pass restore wrapper. It retries only pending durability work after a namespace transition, skips already-restored members, and still preserves remaining rollback snapshots when both attempts fail. The existing three-output rename-failure fixture now injects a one-shot EIO into the first rollback parent-directory fsync; it verifies the retry completes all restores, old file contents survive, all rollback names are cleared, and the publisher returns the original publish error.

## Verification boundary

- Previous exact SHA `a9a04c065b38d645385bc13e67443772d5cf2666` is validated: DNSMasq lifecycle #46327219237 PASS, AI handoff #46327219268 PASS, Process inventory #46327219378 PASS, Process lifecycle regression #46327219352 PASS, and XY-C1 #46327219359 PASS including production-input detection, firmware build, TRX verification and artifact upload. This is L3 evidence for that previous product-source SHA only; no physical router L4 evidence exists.
- Exact SHA `7ce4693026d1ce365e77d0951b40bf4492f2aac9`: DNSMasq lifecycle #46329364748 PASS; AI handoff #46329364734 PASS; Process lifecycle regression #46329364749 PASS; Process inventory #46329364788 PASS. At last poll XY-C1 #46329364810 had passed production-input detection but Build XY-C1 remained IN_PROGRESS; TRX/artifact verification pending. NVRAM boundary audit #46329364805 was also IN_PROGRESS at last poll.
- Exact SHA `0ac4cbc0ae3e533587ef761a508b948154ffd7bc`: DNSMasq lifecycle #46329972786 PASS, AI handoff #46329972750 PASS, Process lifecycle regression #46329972613 PASS, Process inventory #46329972777 PASS and NVRAM transaction boundary audit #46329972669 PASS. XY-C1 #46329972883 passed production-input detection but Build XY-C1 remained IN_PROGRESS at last poll; TRX/artifact verification pending after build. All other exact-head push workflows completed successfully.
- This publisher rollback slice changes `dnsmasq_file.h`, the existing three-output host regression and the DNSMasq workflow source contract. Exact-head DNSMasq lifecycle, AI handoff, process inventory/regression and XY-C1 Build/TRX/artifact Actions must be checked after commit. No local checkout/toolchain is available in this connector session; no local build is claimed.
- If both immediate rollback fsync attempts fail, the publisher continues to fail closed and preserves any still-existing rollback link. The retry state is stack-local; there is no persistent cross-invocation rollback queue. No physical XY-C1 router/runtime validation is available; L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and inspect exact push-triggered Actions for this publisher-rollback SHA. Require DNSMasq lifecycle (including the injected post-rename rollback-fsync failure/retry fixture and source contract), AI handoff, Process inventory/regression and XY-C1 production-input detection + Build + TRX + artifact upload to PASS. If an exact-head job fails, inspect logs and repair it.
2. After exact-SHA verification, continue the remaining DNSMasq DHCP lease-path/generated-output audit only if a new concrete edge case is found. Do not repeat lease path symlink/FIFO/hardlink/owner/mode checks, three-file snapshot-set restore retry, snapshot cleanup retry or static-ARP restore.
3. Then resume the next open P1 reliability/security issue in `REFACTOR_ROADMAP.md`, across Padavan userland rather than staying only in DNSMasq/HTTPD. Keep exact-source XY-C1 evidence separate from host tests and leave L4 unverified without hardware.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

## Mandatory end-of-session handoff checkpoint

Every session MUST inspect the live repository state, including the source/test/build baseline, current branch tip, relevant exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.
