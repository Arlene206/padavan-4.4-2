# Current continuation checkpoint — 2026-11-29

## Current repository state

- Repository: Arlene206/padavan-4.4-2; all development and commits remain on `main`.
- Live main parent for this AP config hardening slice: `b79f1d1b41047bd4d25092d9fd14828608ec9690`; DHCPv4 subnet-mask validation is on `f4ec8aab2fd0af1162cfa6eb4f910756d8adad29` and its source-contract whitespace repair is this parent. CA/storage directory hardening source remains `34d071cdf8c2d7a5155399d04ec04f7477a91876`; p910nd accept fix remains `c570e9711f2d7a11cfb8f3bf3e7153621d3e39cc`; DHCPv6 IA retry remains `95a3a99a2213b98a4a88f792611ae1fd31f30715`.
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

Reject malformed trailing bytes in fixed-width DHCPv4 IPv4-address list options before exporting lease data:

- `fill_envp()` previously guarded only Router option 3 (four-byte addresses) and legacy Routes option 33 (eight-byte destination/gateway pairs). Other `OPTION_IP | OPTION_LIST` values—DNS (6), LPR (9), NIS (41), NTP (42), and WINS (44)—went directly to the generic formatter, whose element-count arithmetic can silently discard a partial final IPv4 address.
- The production guard now derives tuple width from `OPTION_TYPE_MASK`: `OPTION_IP` lists require complete four-byte addresses; `OPTION_IP_PAIR` lists require complete eight-byte pairs. A partial tail is exported as the existing `!invalid!` sentinel so the lease-event validation path rejects the malformed configuration rather than accepting only its valid prefix.
- The shared policy helper and regression name now describe fixed-width lists generally. The regression includes valid and partial DNS server arrays plus the existing router and legacy-route examples; the Python source contract requires the generic `OPTION_LIST`/type-driven production guard and its fail-closed ordering.
- Zero-length options remain governed by the existing option lookup semantics; this slice addresses non-empty lists with incomplete trailing tuples. No local checkout/compiler is available; exact-head tests and firmware validation are pending.

## Verification boundary

- Current parent main SHA: `098dabb5cf1c59e1c4417afebf133abf350b0518`. On this parent, AI handoff #46337508229, HTTPD auth/disclosure #46337508258, MiniUPnP NFQUEUE #46337508260, MiniUPnP select #46337508237, MiniUPnP UDP #46337508231, 802.1x #46337508224 and process inventory #46337508203 were PASS.
- The parent process umbrella #46337508232 was still in progress (iperf3 fail-closed check running; remaining checks pending). Parent XY-C1 #46337508287 was still in pre-build checks with ccache running; Build XY-C1, TRX and artifact upload had not started. These results do not validate this new source commit.
- Previous DHCPv4 source commit `f4ec8aab2fd0af1162cfa6eb4f910756d8adad29` had its host policy binary PASS; exact-head whitespace-normalized DHCP source contract on `b79f1d1b41047bd4d25092d9fd14828608ec9690` passed as run #46337087091. This slice extends the source validation from router/legacy route lists to every fixed-width IP list.
- p910nd transient TCP accept-error regression: source SHA `c570e9711f2d7a11cfb8f3bf3e7153621d3e39cc`, exact run #46336016760 PASS (GNU89/Werror plus ASan/UBSan and source contract).
- Physical router DHCPv4/DHCPv6 interoperability, printer hardware behavior, WAN L4 and the current XY-C1 build/TRX/artifact boundary remain NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, including the source/test/build baseline, current branch tip, relevant exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

## Exact first action for the next GPT

1. Inspect the exact-head Process lifecycle regression and XY-C1 Build/TRX/artifact Actions for the AP config publication hardening. Fix any runtime fixture or semantic contract failure using the failed job log.
2. Check whether DHCPv4 checker normalization on `b79f1d1` is PASS and whether predecessor product SHA `f4ec8aab` completed Build/TRX/artifact; do not wait idly on a PENDING run.
3. Continue a separate P1 reliability/security source fix across Padavan userland after this bounded AP writer slice is green.
4. Preserve the frozen backup and do not repeat startup recovery or legacy PR #1 review.


## Exact first action for the next GPT

1. Inspect the exact-head BusyBox udhcpc event-script regression/source-contract on this commit. Fix any compile, regression or source-contract failure before moving on.
2. Check the exact-head XY-C1 run for Build XY-C1, TRX validation and artifact upload; also refresh the parent process umbrella result #46337508232.
3. Continue an independent cross-userland stability/security source fix while any unrelated Actions remain pending.
4. Preserve the frozen backup branch and do not repeat startup recovery or the closed legacy PR #1 audit.

## Mandatory end-of-session handoff checkpoint

Every session MUST perform a handoff checkpoint before ending. If the current handoff, source baseline and first action remain accurate, leave the handoff untouched; never create a no-op commit merely to synchronize documentation.
