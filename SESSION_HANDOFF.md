# Current continuation checkpoint — 2026-11-30

## Current repository state

- Repository: Arlene206/padavan-4.4-2; all development and commits remain on `main`.
- Latest main parent for this atomic LPRng ACK fix: `74748a68290a9ecada666b6607616eda5c8d2482`; recent source milestones include strict XUPnD selector validation, UDPXY request-line/RTP bounds, Dropbear hardening and OpenVPN TLS certificate verification. The complete prior root development-log window has been restored and its AI documentation check passes on this parent.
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

Fix the LPRng socket ACK path so it sends an exact binary byte and is safe when the peer disconnects:

- `send_ack_packet()` currently derives the length with `strlen()`; the valid zero ACK is therefore sent as a zero-length write instead of the required single NUL byte.
- It also passes `lpd_system_write` to the socket-send retry helper. That adapter calls `write()`, which can deliver SIGPIPE and terminate the worker if a client closes while the ACK is being sent. LPRng already has `lpd_system_send`, which uses `MSG_NOSIGNAL` and returns EPIPE for normal cleanup.
- Send one `unsigned char` using `sizeof(ack_byte)` via `lpd_system_send`; reject a null or negative socket handle before dereferencing it. Add a GNU89/Werror regression proving a zero-valued ACK remains a one-byte payload and extend the existing SIGCHLD/send integration contract to pin the production adapter and byte length.
- Existing LPRng SIGCHLD workflow already path-filters `lpd.c`, the socket-send regression, and `scripts/check_lprng_sigchld.py`; no workflow edits are needed.

## Verification boundary

- Latest completed source-head checks on `5b6d77b9a787ec7856eeabd9e81704ffea410cdd`: UDPXY workflow #46340655868 PASS (request parser, RTP bounds/padding sanitizer test, HTTP complete-send test and source contract); Process inventory #46340655849 PASS; MiniUPnP select #46340655845 PASS; 802.1x #46340655843 PASS; MiniUPnP NFQUEUE #46340655808 PASS; MiniUPnP UDP #46340655917 PASS.
- Restoring the full root `dev_log.md` window plus the RTP implementation/fixture records committed at `74748a68290a9ecada666b6607616eda5c8d2482`; AI handoff workflow #46340920303 PASS on this exact parent.
- NVRAM transaction audit #46340655831 PASS, including the raw userland ioctl/kernel API caller audit.
- XY-C1 firmware validation #46340655819 remains IN_PROGRESS at `Build XY-C1` on exact source SHA `5b6d77b`; setup/input detector/musl sys-queue checks pass, TRX verification and artifact upload are pending. The next source commit may cause the firmware workflow to rerun.
- No local cross-compile, firmware TRX or physical router L4 is claimed. The frozen backup remains untouched.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, including the source/test/build baseline, current branch tip, relevant exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.






## Exact first action for the next GPT

1. Verify the exact-SHA LPRng SIGCHLD/socket-send workflow: require the existing disconnect/SIGPIPE test, new zero-ACK byte regression, and Python production-source contract to pass.
2. Inspect XY-C1 #46340655819 final Build/TRX/artifact status; pending or skipped steps are not success.
3. Continue another independent userland reliability/security source fix while unrelated Actions run; repair exact-SHA failures rather than waiting.
4. Preserve the frozen backup; do not repeat bootstrap recovery or PR #1 review.

## Mandatory end-of-session handoff checkpoint

Every session MUST perform a handoff checkpoint before ending. If the current handoff, source baseline and first action remain accurate, leave the handoff untouched; never create a no-op commit merely to synchronize documentation.
