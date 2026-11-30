# Current continuation checkpoint — 2026-11-29

## Current repository state

- Repository: Arlene206/padavan-4.4-2; all development and commits remain on `main`.
- Live main/source baseline at the start of this slice: `66ba69eebd88c65a1fb8bf17c846011709cc01d9`; the DHCPv6 IA retry fix remains the product baseline at `95a3a99a2213b98a4a88f792611ae1fd31f30715`.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; the root `BACKUP_BRANCH_DO_NOT_TOUCH.md` was read. Do not modify it.
- Remote branch inventory contains only `main` and the named frozen backup.
- Legacy PR #1 is closed and unmerged. Its discussion confirms the valid AliDDNS CA-failure propagation, OpenSSL 3 EVP_MAC helper and package integration were already ported to main in `74b66ff960457379518d13c723c44a3515e6a228`; do not re-port these changes or develop on the legacy PR branch.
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

Complete the p910nd transient TCP accept-error slice and close its documentation-contract validation follow-up:

- Linux `accept(2)` can surface pending TCP network errors (including `ENETDOWN`, `EPROTO`, `ENOPROTOOPT`, `EHOSTDOWN`, `ENONET`, `EHOSTUNREACH`, `EOPNOTSUPP` and `ENETUNREACH`) as `accept()` failures. These describe the queued peer, not a broken listening socket; exiting the server loop drops the printer daemon after one such connection.
- The new `p910nd_accept_error_should_retry()` policy also recognizes `ECONNABORTED`, `EINTR` and nonblocking no-pending results, while preserving fatal treatment for invalid descriptors, resource exhaustion and programming errors.
- GNU89/Werror ASan/UBSan policy tests cover the retryable and fatal error sets. The source contract binds the policy to the production accept loop; the workflow path filter and firmware Makefile dependency include the new header.
- Exact p910nd regression/source-contract run #46336016760 PASS on source commit `c570e9711f2d7a11cfb8f3bf3e7153621d3e39cc`, including GNU89/Werror ASan/UBSan tests. No local checkout or local compile is available; no firmware or router L4 result is claimed.

## Verification boundary

- DHCPv6 Reply retry product source `95a3a99a2213b98a4a88f792611ae1fd31f30715` is validated by the exact-head correction commit `66ba69eebd88c65a1fb8bf17c846011709cc01d9`: DHCPv6 IA publication #46335411283, AI docs #46335411258, MiniUPnP NFQUEUE #46335411330, MiniUPnP UDP #46335411205, MiniUPnP select #46335411190 and 802.1x #46335411184 all PASS.
- The matching product-source XY-C1 run #46335183686 on `95a3a99a2213b98a4a88f792611ae1fd31f30715` remained pending at Build XY-C1 at last check. A newer XY-C1 run #46336016706 was queued for p910nd source SHA `c570e9711f2d7a11cfb8f3bf3e7153621d3e39cc`; Build/TRX/artifact were pending at last check. Do not claim L3 until the corresponding exact product SHA completes Build, TRX and artifact upload.
- Physical DHCPv6 router interoperability / WAN L4 and p910nd live-printer behavior remain NOT VERIFIED.

## Verification of the handoff correction

- AI handoff workflow #46336016736 failed on commit `c570e9711f2d7a11cfb8f3bf3e7153621d3e39cc` because the replacement of the old active-task section inadvertently removed two required end-of-session checkpoint markers. This correction restores the required marker and accuracy rule; no product source or test behavior is changed.
- The p910nd regression itself is already PASS (#46336016760). The exact-head documentation workflow for this correction must pass before the checkpoint is considered closed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, including the source/test/build baseline, current branch tip, relevant exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

## Exact first action for the next GPT

1. Verify the AI handoff documentation workflow on this correction's exact main SHA; its parent failed solely on the two missing checkpoint markers described above.
2. Check whether XY-C1 run #46336016706 on product-source SHA `c570e9711f2d7a11cfb8f3bf3e7153621d3e39cc` completed Build, TRX and artifact upload; continue an independent code fix rather than waiting if pending.
3. Continue cross-userland stability/security work on latest main; preserve the frozen backup branch and do not repeat the completed PR #1 port audit.
