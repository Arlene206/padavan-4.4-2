# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- Active source/test baseline at this checkpoint: main SHA `2d27400f63b4b92569e9291b085f09e88dc4f9bf`; fetch live `main` on takeover because this commit updates CI contracts and handoff/log records only.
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

1. Parent SHA `2d27400f63b4b92569e9291b085f09e88dc4f9bf` contains the previous atomic checker repairs: WAN SIT errno-clear ordering, VPN FIFO checker NameError fix, IPTV lock release errno semantics, and deduplicated XY-C1 RC trigger paths.
2. On exact SHA `2d27400`, WAN callback `52024680427` passed the SIT teardown guard/errno matcher and preceding callback tests, then failed at the later native IPv6 source contract. Production's native static IPv6 address add is intentionally an explicit `status = eval(...)`, followed by `address_added = 1` on success and `native_failed` rollback on failure; it is not wrapped in `WAN6_NATIVE_CHECK`. The current workflow now asserts that explicit status/errno/rollback ordering.
3. VPN server lifecycle `52024680385` passed its earlier FIFO and C regressions and then failed at `check_vpn_server_lifecycle.py:189`: the checker removed whitespace from `boot_services` including inside C string literals but expected the un-compacted log text. The current matcher uses the compacted diagnostic spelling.
4. Firewall Startup `52024680359` passed the preceding C tests and the corrected IPTV lifecycle-lock checker, then failed the inline boot-denial contract. Production captures `vpn_stop_errno` and uses `rc_service_start_status_with_errno()`; the checker still expected the older errno-discarding `rc_first_service_start_status()`. The current workflow contract checks the errno capture and first-error aggregation.
5. Exact SHA `2d27400` PASS: AI handoff `52024680402`, HTTPD `52024680441`, workflow-size guard `52024680434`, 802.1x `52024680330`, MiniUPnP network/lease `52024680443`, options `52024680387`, SSDP bounds `52024680371`, UDP `52024680405`, NFQUEUE `52024680454`, and select bounds `52024680419`.
6. On SHA `2d27400`, XY-C1 `52024680368` and Process inventory `52024680420` remained in progress at last poll. XY steps 16 (DUID staging), 28 (RC errno-helper include scope), 57 (Build), 58 (TRX), and 59 (artifact) were pending; no firmware L3 claim is made.
7. This follow-up changes only two CI source contracts and one embedded workflow contract, plus handoff/log. No production C changed and no local test execution is claimed. The previous fee7 exact-head DHCPv6 IA run `52024447515` PASS; it is not a substitute for exact-head checks after current main.

## Verification boundary

- Exact SHA `2d27400f63b4b92569e9291b085f09e88dc4f9bf`: AI handoff `52024680402`, HTTPD `52024680441`, workflow-size guard `52024680434`, 802.1x `52024680330`, MiniUPnP network/lease `52024680443`, options `52024680387`, SSDP `52024680371`, UDP `52024680405`, NFQUEUE `52024680454`, select `52024680419` PASS.
- Same SHA: WAN DHCP callback `52024680427` failed at the stale native-static-address wrapper assertion after the SIT matcher passed; VPN server `52024680385` failed at the compacted diagnostic expectation; Firewall Startup `52024680359` failed at the stale VPN denial error-aggregation expectation. Their preceding C regression stages passed.
- Same SHA: XY-C1 `52024680368` and Process inventory `52024680420` were IN_PROGRESS at last poll. Build/TRX/artifact and final Process status not yet available.
- Current commit remains workflow/checker/handoff/log-only; local tests NOT RUN. No current-main MIPS firmware Build/TRX/artifact or router L4 result claimed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main`, then inspect only push Actions whose `head_sha` exactly matches it:
- WAN DHCP callback: confirm the explicit native static-address status/errno/rollback contract and all remaining WAN callback assertions pass.
- VPN server lifecycle: confirm the compacted boot failure diagnostic matcher now passes and the rest of the lifecycle contract completes.
- Firewall Startup: confirm the firewall-denial VPN stop captures errno and feeds `rc_service_start_status_with_errno()`; inspect any next failure rather than weakening semantics.
- XY-C1 run `52024680368`: finish the DUID staged-header gate, the RC static-inline helper include-scope check, then require Build, TRX and artifact upload on this exact SHA.
- Process inventory run `52024680420`: finish the full process-lifecycle source/regression gate; do not infer completion while in progress.
- When the red gates pass, continue the next distinct caller-backed P1 RC/PID1 startup-result or service-lifecycle issue in the roadmap. Do not repeat closed WAN IPv6/native-route, WAN selector/sysctl or WDS/APCLI slices without new reproducible evidence.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

