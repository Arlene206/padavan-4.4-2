# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- Active source/test baseline at this checkpoint: main SHA `fee7d3a9c969128f0c7c51e508b8e69d59f96b23`; fetch live `main` on takeover because this commit updates CI contracts and handoff/log records only.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; it is read-only and must not be changed.
- Do not create feature branches, temporary branches, PRs, or force-pushes.

## Engineering baseline and changes completed in this work series

1. DHCPv6 callback error precedence — commit `70c38bcf85aabf557b98180bb1c21129013b27f3`.
   - Path: `trunk/user/rc/src/net_wan6.c`, function `dhcp6c_main()`.
   - A failed callback-settings snapshot or failed LAN/DNS lease publication could previously be masked by a later session-unlock failure.
   - The code now captures/normalizes the unlock errno separately, logs cleanup failure, and preserves the first snapshot/lease errno via `dhcp6c_callback_primary_errno()`. If callback work succeeded but unlocking fails, that cleanup failure remains fatal.
   - Regression coverage uses the shared primary-errno helper in `trunk/user/rc/src/tests/dhcp6c_callback_generation.c`; the WAN callback source contract is in `scripts/check_dhcp6c_start_presence.py`.

2. DHCPv6 malformed IA lifetime handling — commit `a4452a0cdbfd998f2b6fbe1f23fe91b2bc844724`.
   - Paths: `trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcp6c_ia.c`, `dhcp6c_ia_policy.h`, `tests/dhcp6c_ia_publication_policy.c`, and `scripts/check_dhcp6c_ia_publication.py`.
   - The shared IA_NA/IA_PD option parser now discards only the malformed IAADDR/IAPREFIX option when preferred lifetime exceeds valid lifetime, rather than reporting a local `EINVAL` and asking the Reply path to retry the entire packet.
   - GNU89 policy regression cases cover finite, equal, zero, infinity and malformed lifetime combinations.

3. Callback early-exit unlock diagnostics — commits `cae05499f0200491ba8aa4fb46f20ce1c1b92257` and `9e76f093030b125c180b49eadfa58ca3d981baff`.
   - The stale-generation and non-DHCPv6 branches in `dhcp6c_main()` now report failed session unlocks and normalize an empty errno to `EIO`.
   - The source checker validates both early-exit ordering and exact diagnostic strings.

4. Stale DHCPv6 DUID cleanup — commit `62ee71a7f106e6f607a13c1dfaf06888589c91e7`.
   - Path: `trunk/user/rc/src/net_wan6.c`, WAN IPv6 start preparation before optional WAN-MAC override.
   - BusyBox `get_duid(DUID_FILE,...)` reuses any existing DUID file before examining the current hardware identity. Removing the previous file only inside a valid-MAC-override branch left a stale identifier reusable after override removal/invalidity.
   - The bounded, symlink-safe staged unlink now happens before the optional override branch; startup aborts on unlink failure. A config-file regression covers removal of a prior identifier and idempotent missing-file cleanup.

5. Detached daemon rollback regression — commit `d693307ba366fbbdf16fe32b8894e46820254f21`.
   - Path: `trunk/user/rc/src/tests/detached_daemon_start_policy.c`, test `test_pptpd_recovery_keeps_primary_errno_when_child_remains()`.
   - The test now declares and asserts the separate stop errno and uses `detached_daemon_start_rollback_with_ops_and_errno()`, preserving the primary startup error while proving the child remains registered/running on stop failure.
   - This corrected a real regression-binary compile failure; subsequent checker fixes aligned the source contract with the errno-aware caller.

6. CI-only source-checker corrections:
   - `02c5fae854c5b74400388cc2e0247979a6d4fa56` and `f56236454583aa20233aca2ae6b5b2dc86002703`: update the LAN IAPP ordering contract and normalize C macro line-splices in the IPv6 checker.
   - `52d9acabeb0b4fe8f0a1f4b636f879113240f0d3`: replace a double-escaped newline boundary in the detached-daemon test checker.
   - `f95cd5ad8423d49ac3295f1fe683ee7221f1940f`: expect the errno-aware grace rollback helper.
   - `599f328cf0b36661c8cd5320f03cf0b563128c50`: align LAN PID stop errno checking with the captured `signal_errno`.
   - `44e6c8f913abacbbcbc9701ad7ea57dc62d0a76d`: align DHCPv6 callback primary-error checking with `dhcp6c_callback_primary_errno()`; align firmware stop errno checking with `rc_service_lifecycle_restore_errno()`.
   - Previous checker-only corrections are recorded in the commit history; current exact-head failures are tracked below.

7. Callback retained-lock audit:
   - Existing fault-injection coverage in `dhcp6c_callback_generation.c` addresses retained descriptor reuse, unowned poison rejection, failed-unlink lock retention, waiter exclusion and successful generation recovery.
   - No further retained-lock defect was established in the prior investigation. Do not repeat it without new source or CI evidence.

## Active task

1. Production linker fix remains on main at `6153b9ff11a0112406107021e25a54e95843218e`: direct `service_start_status.h` includes in `net_lan6.c`, `net_wan6.c`, `vpn_client.c`, and `vpn_server.c`, plus the caller include-scope checker. Exact XY-C1 run `52024219225` FAILED before Build at step 16, `Verify DHCPv6 DUID staged-header contract`, because the shared XY-C1 push path list contains duplicate entries for those RC source files (the checker first reported duplicate `net_wan6.c`). The current workflow deduplicates the four exact path entries while keeping one trigger for each. Build, TRX, artifact and the new include-scope step were skipped in that run.
2. DHCPv6 IA offset correction is already committed on main at `fee7d3a9c969128f0c7c51e508b8e69d59f96b23`: it now locates `close(sk);` in the same compacted source coordinate space as the success/reset/error-log offsets. Exact-head DHCPv6 run `52024447515` was in progress at last poll. AI handoff `52024447501` on the same SHA PASS.
3. WAN DHCP callback run `52024219342` on SHA `6153b9f` passed its earlier tests and failed at inline Python line 1307 because the SIT branch matcher omitted production's `errno=0;` before `eval("ip", "link", "set", ...)`. The current workflow correction checks the SIT guard and errno-clear-before-eval order separately.
4. VPN server lifecycle `52024219415` on SHA `6153b9f` passed preceding xl2tpd/VPN C regressions and the first FIFO contract, then crashed at `check_vpn_client_control_fifo.py:173` with `NameError: require is not defined`. The checker has no such helper; the current correction uses the built-in assert with the same condition/diagnostic.
5. Firewall Startup `52024219411` on SHA `6153b9f` passed its preceding VLAN, IGMP, IPTV NVRAM and ZeroConf regressions, then failed `check_iptv_proxy_lifecycle_lock.py:143`. Production stores the release errno locally, logs using that saved value, then restores global errno; when a primary status already exists it restores `saved_errno`. The current contract checks those actual failure and primary-error paths instead of requiring an unnecessary pre-log global errno write.
6. Process inventory `52024219464` on SHA `6153b9f` PASS. LLTD daemon lifecycle `52024290917` on SHA `4effca7` PASS. AI docs `52024247501`? No: exact SHA `fee7d3a` AI docs run `52024447501` PASS. Process inventory `52024290891` on `4effca7` was still in progress at last poll.
7. This follow-up changes three source checkers and deduplicates four equivalent XY-C1 trigger entries, plus handoff/log. No production C changes or local test execution are claimed. Exact-head reruns must pass before closing these gates. L3/L4 remain unverified.

## Verification boundary

- SHA `6153b9ff11a0112406107021e25a54e95843218e`: DHCPv6 IA `52024219337`, WAN callback `52024219342`, VPN server `52024219415`, Firewall Startup `52024219411` and XY-C1 `52024219225` failed at checker/path-preflight stages. Their preceding C regression steps passed where reached. XY-C1 Build/TRX/artifact were skipped because the DUID path-list gate failed first.
- Same SHA PASS: Process inventory `52024219464`, VPNC attach `52024219241`, WAN interface teardown `52024219149`, WAN 6rd `52024219182`, WAN native route `52024219178`, DHCPv6 config durability `52024219176`, 802.1x `52024219080`, AI docs `52024219408`, and multiple MiniUPnP suites.
- SHA `4effca7f5058bbde0da4ed295202139169c6b97d`: LLTD `52024290917`, AI docs `52024290832`, HTTPD `52024290877`, NFQUEUE `52024290894`, network/lease `52024290846`, options `52024290860` and UDP `52024290835` PASS; Process inventory `52024290891` was in progress.
- SHA `fee7d3a9c969128f0c7c51e508b8e69d59f96b23`: AI docs `52024447501` and the listed MiniUPnP suites PASS; DHCPv6 IA `52024447515` was in progress.
- Current commit is CI-contract/handoff/log-only; local tests NOT RUN. No full current-main MIPS Build/TRX/artifact or physical-router L4 result claimed. L3/L4 NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main`, then inspect only `push` Actions whose `head_sha` exactly equals it:
- DHCPv6 IA: inspect the exact-head run `52024447515` and ensure the compacted-offset fix passes every remaining IA assertion.
- WAN DHCP callback: verify the corrected SIT guard and errno-clear-before-eval contract on the new exact SHA.
- VPN server lifecycle: verify `check_vpn_client_control_fifo.py` reaches its final assertion without NameError.
- Firewall Startup: verify release errno capture/log/restore and primary-error preservation assertions.
- XY-C1: verify DUID staged-header preflight now passes after path deduplication, the RC helper include-scope checker executes, then require Build, TRX and artifact on one exact SHA.
- Process inventory: finish the exact-head Process run `52024290891` or its replacement; LLTD matcher run `52024290917` already passed.
- When all red gates are green, resume the next distinct caller-backed P1 startup/service-lifecycle task from the roadmap. Do not repeat completed WAN IPv6/native-route, selector/sysctl or WDS/APCLI slices without new evidence.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

