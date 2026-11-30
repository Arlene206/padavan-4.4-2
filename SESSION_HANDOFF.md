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

Reject malformed XUPnD IPTV integration selectors before publishing the generated Lua configuration:

- The IPTV UI exposes xupnpd_udpxy as the exact values 0 (No) and 1 (Yes). The startup path previously treated every readable value other than 1 as disabled, so corrupted values such as 2, true or whitespace silently suppressed the generated cfg.udpxy_url integration.
- Add a strict parser that preserves the legacy absent-key default (empty string means disabled), accepts only empty/0/1, and returns EINVAL for all other values. On invalid input, abort the XUPnD staged configuration before the pair publisher can replace the live files.
- Extend the existing XUPnD GNU89/Werror ASan/UBSan regression with valid, malformed, NULL and output-pointer cases. Pin production call ordering and helper/test presence in both the Python integration checker and the Process lifecycle workflow's embedded source contract.
- This is an RC userland change. Do not change the UI, port-range policy, or the frozen backup.

## Verification boundary

- Parent main SHA: 7cebea5a6bbdf93965526e8bfa1341839400818f.
- BusyBox udhcpc event-script regression #46338562053 PASS on exact parent 7cebea5a6bbdf93965526e8bfa1341839400818f: GNU89 -Wall -Wextra -Werror, ASan/UBSan test prints PASS; scripts/check_udhcpc_script_status.py source contract also PASS, including the new fixed-width scalar guard.
- Process lifecycle regression #46338562263 on that parent was still IN_PROGRESS at last check; all completed steps were successful, including XUPnD unique-temp file safety and AP relay lock cleanup. Process inventory #46338562291, WAN DHCP callback #46338562154, USB storage #46338562103, 802.1x #46338562092, MiniUPnP UDP/select/NFQUEUE #46338562271/#46338562062/#46338562046, DHCPv6 retry #46338562043 and AI handoff #46338562178 were PASS.
- XY-C1 firmware validation #46338562148 on the same parent was still building: all setup and pre-build validation steps passed; Build XY-C1 was IN_PROGRESS and TRX verification/artifact upload were pending. The previous parent run #46338253380 skipped those three steps and is not firmware validation.
- NVRAM transaction audit #46338562161 was still executing its raw ioctl/API caller audit; its preceding host checks passed.
- No local firmware build, local host compilation or physical router L4 is claimed. Hardware interoperability remains NOT VERIFIED. The new XUPnD selector regression and source contracts are pending on the next exact commit's Actions.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, including the source/test/build baseline, current branch tip, relevant exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.




## Exact first action for the next GPT

1. Inspect the exact-SHA Process lifecycle regression for the strict XUPnD selector helper: run the GNU89/Werror ASan/UBSan host regression and both production source-contract checks; diagnose any failure from its job log.
2. Check the exact-SHA XY-C1 workflow for an actually executed Build XY-C1, TRX verification and artifact upload; a skipped or pending step is not a pass.
3. Check completion of the parent Process lifecycle and NVRAM transaction audits, then continue another independent userland reliability/security fix.
4. Preserve the frozen backup; do not repeat startup recovery or the closed legacy PR #1 audit.

## Mandatory end-of-session handoff checkpoint

Every session MUST perform a handoff checkpoint before ending. If the current handoff, source baseline and first action remain accurate, leave the handoff untouched; never create a no-op commit merely to synchronize documentation.
