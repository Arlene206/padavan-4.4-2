# Current continuation checkpoint — 2026-11-30

## Current repository state

- Repository: Arlene206/padavan-4.4-2; all development and commits remain on `main`.
- Latest source main before this checkpoint: `5b6d77b9a787ec7856eeabd9e81704ffea410cdd`; recent fixes include strict XUPnD IPTV selector validation (`f7fada6` plus checker correction `1d044199`), UDPXY HTTP request-line framing (`347b5ece`) and UDPXY RTP variable-header/padding bounds (`58166de` plus RTP fixture correction `5b6d77b`). Earlier DHCPv4, CA/storage, p910nd and DHCPv6 milestones remain in the verified source history below.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; the root `BACKUP_BRANCH_DO_NOT_TOUCH.md` was read. Do not modify it.
- Remote branch inventory contains only `main` and the named frozen backup.
- Legacy PR #1 is closed and unmerged. All 13 changed paths were reviewed against current main: CA-failure propagation, OpenSSL 3 EVP_MAC helper, package integration and associated tests/workflow already exist on main in later or stronger form; no port is required. Do not develop on the legacy PR branch.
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

The UDPXY RTP variable-header/padding fix is implemented and its corrected exact-SHA regression now passes. The immediate outstanding work is to restore the lossless development-log root window after an accidental overwrite, then verify the newly triggered AI handoff contract and finish the still-running firmware/NVRAM jobs.

- Production fix commit: `58166de6e56de6ac0fa9ff3e8427e215625556be`. It corrects RTP extension offsets after the full CSRC list, unsigned extension word decoding, structural bounds even when payload verification is disabled, nonzero/in-range padding, incremental file-reader header reads and one-byte-short stream probing.
- Follow-up fixture commit: `5b6d77b9a787ec7856eeabd9e81704ffea410cdd`. The first RTP Actions run failed only because the no-CSRC fixture placed the extension profile at bytes 14–15; this was corrected to bytes 12–13, with the word count at 14–15.
- The root `dev_log.md` was accidentally replaced by only the newest record in the RTP implementation/follow-up commits. Restore the complete prior 57-record root window from the 35bb8ef parent and prepend the RTP implementation + fixture-verification records. Keep it within the existing 20–119 root-record policy; do not rotate or modify archives for this repair.

## Verification boundary

- Exact source/head `5b6d77b9a787ec7856eeabd9e81704ffea410cdd`: UDPXY workflow #46340655868 PASS, including the GNU89/-Werror ASan/UBSan request parser, corrected RTP variable-header/padding regression, HTTP complete-send regression and Python source/workflow contract.
- Same exact SHA: Process lifecycle inventory #46340655849 PASS; MiniUPnP select #46340655845 PASS; 802.1x #46340655843 PASS; MiniUPnP NFQUEUE #46340655808 PASS; MiniUPnP UDP datagram #46340655917 PASS.
- AI handoff documentation #46340655832 FAIL only because the prior RTP commits accidentally truncated root `dev_log.md` to one entry. The present commit restores the full prior log window plus the two missing RTP records; AI verification will be rerun on this new exact SHA.
- NVRAM audit #46340655831 remains IN_PROGRESS in its raw userland ioctl/kernel API caller audit; preceding compile, permission-policy and lock tests passed.
- XY-C1 firmware validation #46340655819 remains IN_PROGRESS at `Build XY-C1`. Firmware input detection and atomic musl sys/queue installation passed; TRX verification and artifact upload are still pending. Do not claim firmware success until both execute and pass.
- No local cross-compile, firmware TRX or physical router L4 is claimed. The frozen backup remains untouched.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, including the source/test/build baseline, current branch tip, relevant exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.






## Exact first action for the next GPT

1. Verify the AI handoff documentation contract triggered by the root-log restoration commit; it must validate the restored root window and existing archive indexes without altering the archives.
2. Check NVRAM audit #46340655831 and XY-C1 #46340655819 to final conclusions. Firmware success requires Build XY-C1, TRX verification and artifact upload all PASS.
3. Continue another independent cross-userland reliability/security source fix; do not wait for unrelated pending Actions.
4. Preserve the frozen backup; do not repeat startup recovery or the closed PR #1 review.

## Mandatory end-of-session handoff checkpoint

Every session MUST perform a handoff checkpoint before ending. If the current handoff, source baseline and first action remain accurate, leave the handoff untouched; never create a no-op commit merely to synchronize documentation.
