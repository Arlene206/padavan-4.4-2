# Current continuation checkpoint — 2026-11-30

## Current repository state

- Repository: Arlene206/padavan-4.4-2; all development and commits remain on `main`.
- Current main before this handoff correction: `5084ec0a672c601ae8bc2fedbd38fc13dc698362`; Dropbear daemon-argument/storage hardening is the active source slice.
- Parent d69 exact-SHA MTD save/backup #46345458919, USB storage hotplug #46345458917 (including BusyBox ash lifecycle and full storage caller graph), AI docs #46345458935, Process inventory #46345458955, MiniUPnP UDP #46345458923, NFQUEUE #46345458941, select #46345458970 and 802.1x #46345458910 all PASS.
- MTD production-source XY-C1 run #46344952721 completed SUCCESS on product SHA `0bcf948bd9299e1849e0e60a554f2e53da67ad56`; Build XY-C1, TRX verification and artifact upload all PASS. This verifies the MTD source ancestor, not the later Dropbear source slice.
- On exact main SHA `5084ec0a672c601ae8bc2fedbd38fc13dc698362`, Process inventory #46346423345 and MiniUPnP/802.1x regressions PASS; Process lifecycle #46346423448 and XY-C1 #46346423437 remain IN_PROGRESS. AI handoff docs #46346423367 FAILED only because this handoff lost its mandatory checkpoint section; this correction restores the required contract.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Remote branch inventory remains `main` plus the named frozen backup. Legacy PR #1 remains closed/unmerged and requires no port.
- Recovery was completed once. Do not repeat completed audits or modify the immutable archive.

# Cross-session execution mandate

Continue one implementation stream. The loop is source fix, focused regression, one atomic main commit, non-forced expected-SHA update, then exact-SHA Actions. PASS continues; FAIL is diagnosed and fixed; PENDING permits other independent work. Do not wait idly, repeat completed audits, weaken tests, or manufacture no-op commits.

Every multi-file task creates all blobs, one complete tree, one commit with latest main as parent, then updates main with force:false and expected_sha. Never publish per-file intermediate commits. Keep product-source changes in the XY-C1 firmware-input gate. Before context exhaustion, finish a safe slice and update this handoff with exact SHA, tests, Actions and next action.

## Verified source milestones

- `4a195731f7d3417122ab5d8482df85406d9fdb24`: MTD save-failure/retry and Python source/CLI status contracts PASS (#46344413835); AI docs #46344413891, MiniUPnP UDP #46344413922, NFQUEUE #46344413845, 802.1x #46344413858 and MiniUPnP select #46344413837 PASS. TTYD XY-C1 #46343099111 finished with Build, TRX and artifact upload PASS. MTD XY-C1 #46344246991 on product-source ancestor `e5e3c06f` remains IN_PROGRESS at Build.
- `b8a84562180d73d5859e275e08ea54700eb5a7b6`: added the isolated MTD save retry test to a dedicated host workflow and initial helper status contract. First exact run #46344059589 exposed that local-only status did not update the script-level `result` consumed by `exit $result`; its MTD failure injection correctly rejected the false-success exit. The helper is corrected to retain global first-error state and return the same status, with a per-process hash staging suffix enforced by the checker; exact rerun pending.
- `8c24cdf7309af5199f5a4984ab648b60b2ff6927`: atomic Redsocks country-zone download publication with partial-transfer cleanup/retry and exact runtime/source-contract verification. Redsocks #46343680221, AI docs #46343680242, MiniUPnP UDP #46343680215, select #46343680230, NFQUEUE #46343680231 and 802.1x #46343680323 PASS. The preceding `e8298628` CI failure was a malformed generated shell test line 514; corrected test fixture and checker passed on this exact SHA.
- `da116f0f86743a45d120bcb10061b1a7b7b4b590`: ttyd rejects zero/zero-padded-zero service ports; exact Process checked-NVRAM regression #46343098960 and AI docs #46343098943 PASS; XY-C1 #46343099111 remains in progress at Build with TRX/artifact pending.
- `da116f0f86743a45d120bcb10061b1a7b7b4b590`: `ttyd_normalize_port()` now rejects zero and zero-padded zero after decimal normalization. Exact Process lifecycle/ttyd regression #46343098960 PASS; AI docs #46343098943 PASS; Process inventory #46343099026 PASS; MiniUPnP UDP #46343099041, select #46343099017, NFQUEUE #46343099014 and 802.1x #46343098933 PASS. Exact XY-C1 #46343099111 still IN_PROGRESS at Build when last polled; TRX/artifact pending.
- `3807d16db9ea767a8dda76a14927b74ebe957fd5`: infosvr transaction-ID source contract correction; exact infosvr #46342800168 and AI docs #46342800173 PASS.
- `3807d16db9ea767a8dda76a14927b74ebe957fd5`: corrected the infosvr checker to expect the updated transaction-ID regression PASS message after #46342670100 exposed that single stale assertion. Exact infosvr #46342800168, AI docs #46342800173, MiniUPnP UDP #46342800220, select #46342800159, NFQUEUE #46342800178 and 802.1x #46342800188 PASS. XY-C1 #46342800162 skipped Build/TRX/artifact because no additional product-source input changed in this checker/docs correction; production infosvr SHA `1a9294e6` XY-C1 #46342670269 remains IN_PROGRESS at Build when last polled.
- `1a9294e6cab31b57e54ff34d1045bf78096ebdee`: infosvr GETINFO / GETINFO_MANU response headers now echo the request transaction `Info` field; exact GNU89/Werror ASan/UBSan policy binaries PASS, source contract initially failed only on obsolete test output text and was corrected in `3807d16d`.
- `0bf77ae4503decb7f00a37b53164cf039153f8f4`: Networkmap DHCP lease-file missing-path cleanup uses a bare return matching the helper's void signature; exact Networkmap signal stability #46342459519 PASS.
- `0bf77ae4503decb7f00a37b53164cf039153f8f4`: Networkmap `lookup_dhcp_list()` now uses a bare return when the DHCP lease file is unavailable and removes unused locals/counter. Exact networkmap signal-stability workflow #46342459519 is IN_PROGRESS; its source contract has not yet completed.
- `06d866fb4e6e2b1933cabfde961d552e4130d73d`: p910nd lock metadata requires a regular, single-link inode owned by the effective daemon UID and not group/other writable; new lock files use mode 0600. Exact p910nd SIGPIPE/lock regression #46341985986 PASS.
- `14a27188866996859a58273240ac6102f1c76e6f`: LPRng zero ACK is sent as one binary byte using the MSG_NOSIGNAL socket-send adapter; exact LPRng regression #46341408412 PASS.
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

Harden Dropbear's persistent SSH host-key and daemon-argument storage:

- `trunk/user/dropbear/sshd.sh` previously created the storage directory mode 0755 without verifying its owner, while `func_get_extra_args()` followed an unchecked `extra_args` path for both default-file redirection and later reads. A dangling link could redirect the privileged default write; symlink/FIFO/hard-link inputs could redirect argument consumption or permission changes.
- This slice binds the storage directory to the launching effective UID and mode 0700. The extra-argument file is created using umask 077 plus shell noclobber (exclusive creation), then required to be a same-owner, singly-linked regular non-symlink file and restricted to mode 0600 before reading.
- `trunk/user/dropbear/tests/dropbear_daemon_lifecycle.sh` adds default/regular-file compatibility and hostile symlink, dangling symlink, FIFO and hard-link cases, including assertions that external targets remain untouched.
- `scripts/check_process_lifecycle_integration.py` pins the new source and fixture contracts. The Process workflow already watches the production script, fixture and checker on both push and pull_request; the XY-C1 workflow already watches `sshd.sh`, so no workflow-filter edits are needed.
- The prior MTD backup cleanup fix remains committed; its d69 MTD/USB regressions and the MTD-source XY-C1 Build/TRX/artifact run #46344952721 all PASS. The exact Dropbear Process and XY-C1 checks remain pending on current source SHA `5084ec0`.

## Verification boundary

- Parent main SHA for this Dropbear slice: `d69fb8df8dc4522ac41ce34d7ecedd9fdba19045`. No local shell execution is available in this session; no local test pass is claimed.
- On exact parent SHA `d69fb8df8dc4522ac41ce34d7ecedd9fdba19045`, MTD save/backup #46345458919, USB hotplug #46345458917, AI docs #46345458935, Process inventory #46345458955, MiniUPnP UDP #46345458923, NFQUEUE #46345458941, select #46345458970 and 802.1x #46345458910 all PASS.
- MTD production-source XY-C1 #46344952721 completed Build XY-C1, TRX verification and artifact upload successfully on exact product SHA `0bcf948bd9299e1849e0e60a554f2e53da67ad56`; this does not validate Dropbear.
- On exact SHA `5084ec0a672c601ae8bc2fedbd38fc13dc698362`, Process inventory #46346423345, MiniUPnP NFQUEUE #46346423417, UDP #46346423426, select #46346423373 and 802.1x #46346423456 PASS. Process lifecycle #46346423448 and XY-C1 #46346423437 remain IN_PROGRESS. AI docs #46346423367 FAILED because the handoff checkpoint section was omitted; this commit restores the required heading and rule.
- Exact-head Dropbear shell regression/source contract remains pending in Process #46346423448; exact-head XY-C1 Build/TRX/artifact remains pending in #46346423437. BusyBox ash/MIPS behavior, live SSH interoperability and hardware L4 are NOT VERIFIED.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, including the source/test/build baseline, current branch tip, relevant exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit merely to synchronize documentation.

## Exact first action for the next GPT

1. Fetch the live `main` SHA and inspect its exact-head Process lifecycle run. Require the Dropbear extra-argument adversarial fixture and Python source contract to pass.
2. Inspect the exact same-SHA XY-C1 run triggered by `trunk/user/dropbear/sshd.sh`; require Build XY-C1, TRX verification and artifact upload to all pass before marking L3 verified.
3. Recheck USB storage run #46345458917 and the MTD-source XY-C1 run #46344952721. Diagnose any exact-head failure; if pending, continue independent work without waiting.
4. If Dropbear checks pass, continue with the next highest-priority independent userland stability/security defect. Preserve the frozen backup and do not repeat completed MTD cleanup work.

## Mandatory end-of-session handoff checkpoint

Every session MUST perform a handoff checkpoint before ending. If the current handoff, source baseline and first action remain accurate, leave the handoff untouched; never create a no-op commit merely to synchronize documentation.
