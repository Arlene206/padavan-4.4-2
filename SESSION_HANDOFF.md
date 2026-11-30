# Current continuation checkpoint — 2026-11-29

## Current repository state

- Repository: Arlene206/padavan-4.4-2; all development and commits remain on `main`.
- Live main parent for AP config filtering follow-up: `67f0f26c39eb8aef234d5a571ae80e9c26a0fc00`; DHCPv4 subnet-mask/source-contract repair is `b79f1d1b41047bd4d25092d9fd14828608ec9690`, and the latest fixed-width DHCPv4 IP-list validation is on this parent. CA/storage directory hardening source remains `34d071cdf8c2d7a5155399d04ec04f7477a91876`; p910nd accept fix remains `c570e9711f2d7a11cfb8f3bf3e7153621d3e39cc`; DHCPv6 IA retry remains `95a3a99a2213b98a4a88f792611ae1fd31f30715`.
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

Reject malformed DHCPv4 fixed-width scalar options before exporting lease data:

- `xmalloc_optname_optval()` formats multiple values by repeatedly consuming its base type width even when the DHCP option is not flagged `OPTION_LIST`. Its own source comment records this unfinished constraint. A malformed scalar can therefore be exported as a truncated/partial string or as repeated values instead of rejecting the entire DHCP event.
- The `fill_envp()` production path now validates every non-list scalar with type `OPTION_IP`, `OPTION_U8`, `OPTION_U16`, `OPTION_U32` or `OPTION_S32` against the exact width in `dhcp_option_lengths[]`. A mismatch is converted to the existing `!invalid!` sentinel before generic formatting, so event-script lease validation can fail closed. Variable-length strings and custom encodings (DNS names, SIP, static routes, 6RD) and legitimate `OPTION_LIST` paths are excluded.
- Added a host regression covering 1-, 2- and 4-byte valid scalar widths and zero, short, overlong, mismatched-width, NULL and zero-width cases. The source contract pins the option-type guard and verifies invalid-sentinel handling precedes conversion.
- The previous AP process umbrella now passes on the immediate parent: run #46338253515 PASS. XY-C1 run #46338253380 reports overall workflow success but the Build XY-C1, TRX and artifact-upload steps were all SKIPPED, so this is explicitly NOT a firmware-build validation.
- No local checkout/compiler or physical router L4 is available; the new exact-head DHCP regression and any firmware build triggered by this source commit remain pending until Actions report them.

## Verification boundary

- Parent main SHA: `ff7d4810a1971f263e3f5c5888dc56d70f67cfee`.
- AP Process lifecycle regression #46338253515 PASS on exact parent `ff7d4810a1971f263e3f5c5888dc56d70f67cfee`, including the corrected AP publication/symlink/lock test.
- Process inventory #46338253439, AI handoff #46338253469, MiniUPnP NFQUEUE #46338253522, select #46338253401, UDP #46338253395 and 802.1x #46338253470 PASS on that same SHA.
- XY-C1 #46338253380 is marked SUCCESS at workflow level, but Build XY-C1, TRX verification and artifact upload each have conclusion SKIPPED. Do not claim firmware validation from this run.
- DHCPv4 fixed-width IP-list validation #46337673322 PASS on SHA `67f0f26c39eb8aef234d5a571ae80e9c26a0fc00`; p910nd transient accept-error regression #46336016760 PASS on SHA `c570e9711f2d7a11cfb8f3bf3e7153621d3e39cc`.
- Physical DHCP/AP/router interoperability, printer hardware behavior and WAN L4 remain NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, including the source/test/build baseline, current branch tip, relevant exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.




## Exact first action for the next GPT

1. Inspect the exact-head BusyBox udhcpc GNU89/Werror ASan/UBSan regression and Python source contract for this scalar-width guard; repair any compile, unit-test or source-contract failure before continuing.
2. Check the exact-head XY-C1 workflow for an actual executed Build XY-C1, TRX check and artifact upload. The parent workflow's three corresponding steps were skipped, not passed.
3. Check the exact-head AP/process regression and preserve its PASS while continuing another independent reliability/security source fix.
4. Preserve the frozen backup; do not repeat startup recovery or the closed legacy PR #1 audit.

## Mandatory end-of-session handoff checkpoint

Every session MUST perform a handoff checkpoint before ending. If the current handoff, source baseline and first action remain accurate, leave the handoff untouched; never create a no-op commit merely to synchronize documentation.
