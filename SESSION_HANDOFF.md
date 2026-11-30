# Current continuation checkpoint — 2026-11-29

## Current repository state

- Repository: Arlene206/padavan-4.4-2; all development and commits remain on `main`.
- Live engineering/source baseline before this checker correction: `95a3a99a2213b98a4a88f792611ae1fd31f30715` — `fix(dhcp6c): preserve IA lease deadlines across reply retries`.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; the root `BACKUP_BRANCH_DO_NOT_TOUCH.md` was read. Do not modify it.
- Remote branch inventory contains only `main` and the named frozen backup.
- Legacy PR #1 is closed and unmerged. Its head `ba48e22609e0c81ad757b06756fe91d05f39cbf6` is 17 commits ahead / 6,361 behind current main (merge base `9d5a5cb4ab574c0e610ed7a0815c0b1ad749da74`); compare reports 13 changed paths, primarily AliDDNS/HMAC/CA bootstrap plus three canonical docs. Valid unmerged work still needs source-level review and safe porting directly to main; do not develop on its former branch or reopen the PR.
- Recovery has been completed once. Do not repeat completed audits.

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

Repair the exact-main-SHA DHCPv6 IA publication workflow failure. This is a checker-only defect, not a demonstrated production regression:

- Source commit `95a3a99a2213b98a4a88f792611ae1fd31f30715` introduced Reply-XID deduplication and original monotonic receive-time retention, so retries no longer refresh existing IA prefix lifetimes or restart server T1/T2 deadlines. It also tracks local timer origin separately and skips a fully applied Reply until a new XID.
- Exact push run #46335183715 failed only in `scripts/check_dhcp6c_ia_publication.py:188`: the checker still searched for the removed pre-change expression `if (sp->pa.vltime == 0)`. Production now correctly computes `remaining_vltime` from the retained monotonic origin and checks `if (remaining_vltime == 0)` before expiry cleanup and downstream reconciliation.
- Its GNU89/Werror ASan/UBSan policy binaries all passed before the source checker ran: IA publication/retry, IAID parsing, PD SLA, config cleanup, DHCPv6 option bounds, callback generation, timer traversal, packet-info, libbb ancillary bounds and WAN interface-name tests.
- This slice changes only the stale source assertion to the actual remaining-lifetime guard. No production source behavior is modified.

## Verification boundary

- Parent source SHA `95a3a99a2213b98a4a88f792611ae1fd31f30715`: AI handoff #46335183700 PASS; BusyBox DHCPv6 Reply script retry #46335183687 PASS; WAN DHCP callback #46335183673 PASS; udhcpc event script status #46335183620 PASS; Process inventory #46335183707 PASS.
- Parent DHCPv6 IA publication #46335183715 FAIL is isolated to the stale source assertion described above. The host C regression binaries passed in that run; the Python source contract did not.
- Still PENDING at last observation on that exact parent SHA: XY-C1 firmware #46335183686 (install dependencies stage), NVRAM audit #46335183658, USB storage #46335183649 and Process lifecycle regression #46335183690. No L3 result is claimed yet.
- Physical DHCPv6 router interoperability / WAN L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

## Mandatory end-of-session handoff checkpoint

Every session MUST inspect the live repository state, including the source/test/build baseline, current branch tip, relevant exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.## Exact first action for the next GPT

1. Fetch the live `main` head and inspect exact push Actions for this checker correction. On its SHA, require DHCPv6 IA publication to PASS; inspect XY-C1 #46335183686 on parent SHA `95a3a99a...` for Build, TRX and artifact outcomes; check the still-pending NVRAM, USB storage and Process lifecycle runs without idly waiting.
2. Continue the required read-only inventory of closed, unmerged PR #1: review each of its 13 changed paths against current main, distinguish genuinely required AliDDNS/CA/HMAC changes from stale or incompatible work, and port only valid work directly to latest main in bounded atomic commits. The PR head is evidence only, never a development/validation target.
3. After the blocking failure is green, resume repository-wide P1 stability/security work on main. Preserve the backup branch. Physical router L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

## Mandatory end-of-session handoff checkpoint

Every session MUST inspect the live repository state, including the source/test/build baseline, current branch tip, relevant exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.
