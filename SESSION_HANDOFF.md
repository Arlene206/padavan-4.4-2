# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- Active source/test baseline at this checkpoint: main SHA `0b797e1262e275a3ef17d5252ed9958042fd5a32`; fetch live `main` on takeover because this commit updates CI contracts and handoff/log records only.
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

1. Parent SHA `0b797e1262e275a3ef17d5252ed9958042fd5a32` contains the native static-address, VPN boot diagnostic and firewall denial contracts from the previous checkpoint. Exact-head Firewall Startup `52025047508` PASS; WAN `52025047538` and VPN `52025047497` still fail on second-order compacted-source mismatches.
2. WAN run `52025047538` passed the SIT teardown contract and preceding C regressions, then raised `ValueError: substring not found` at the new static-address rollback source check. The workflow compacts `native_start`, so C's `goto native_failed;` becomes `gotonative_failed;`; the current fix updates the expected compact token. The explicit eval/success flag/failure errno/rollback sequence remains required.
3. VPN server run `52025047497` passed preceding GNU89/ASAN/UBSAN C tests and earlier source contracts, then failed at `check_vpn_server_lifecycle.py:791`. It strips whitespace from `start_gate`, including spaces inside the C diagnostic string, while expecting the un-compacted diagnostic; this checkpoint updates the lease-clear log fragment to its compact form.
4. Process inventory run `52024680420` on SHA `2d27400` passed many preceding shell/C checks, then failed parsing `scripts/check_process_lifecycle_integration.py:2561` with `SyntaxError: unexpected character after line continuation character`. The broken triple-escaped quote in the Samba log matcher is replaced by a valid single-quoted Python string; exact-head Process run needed.
5. Exact SHA `0b797e1` PASS: Firewall Startup `52025047508`, AI handoff `52025047605`, HTTPD `52025047889`, 802.1x `52025047466`, workflow-size guard `52025047505`, MiniUPnP network/lease `52025047519`, options `52025047516`, SSDP bounds `52025047514`, UDP `52025047462`, NFQUEUE `52025047551`, and select bounds `52025047433`.
6. XY-C1 run `52024680368` on SHA `2d27400`: DUID staged-header step 16 PASS, RC static-inline helper include-scope step 28 PASS, Build step 57 was IN_PROGRESS at last poll; TRX step 58 and artifact step 59 pending. This is not current-tip firmware validation.
7. Current follow-up changes two checker contracts plus one checker syntax error, handoff and log only. No production C change and no local test execution claimed. L3 firmware and L4 hardware remain unverified.

## Verification boundary

- SHA `0b797e1262e275a3ef17d5252ed9958042fd5a32`: Firewall Startup `52025047508` PASS; WAN callback `52025047538` and VPN server `52025047497` FAIL at the compacted source contracts described above.
- Same SHA PASS: AI docs `52025047605`, HTTPD `52025047889`, 802.1x `52025047466`, file-size guard `52025047505`, and MiniUPnP network/lease `52025047519`, options `52025047516`, SSDP `52025047514`, UDP `52025047462`, NFQUEUE `52025047551`, select `52025047433`.
- Process inventory `52024680420` on prior SHA `2d27400` failed at Python parse time in the Samba matcher; no current-tip result yet.
- XY-C1 `52024680368` on `2d27400`: DUID and helper-include gates PASS, firmware Build IN_PROGRESS at last poll, TRX/artifact pending.
- Current commit is checker/workflow/handoff/log-only; local tests NOT RUN. No verified Build+TRX+artifact on current tip and no router L4 result.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main`, then inspect only push Actions whose `head_sha` exactly matches it:
- WAN callback: confirm the compact-token rollback check and complete the remainder of the callback regression.
- VPN server lifecycle: confirm the lease-clear failure matcher now uses compacted literal text and reach the remaining policy/source contracts.
- Process inventory: confirm the Samba matcher is syntactically valid; inspect the next failed assertion only after Python parses and the full preceding test suite runs.
- XY-C1: finish the existing ancestor Build and subsequent TRX/artifact steps, but require a current-tip same-production-source Build + TRX + artifact before L3.
- Once these gates pass, continue the next distinct caller-backed P1 startup/service-lifecycle item from the roadmap. Avoid repeating previously closed WAN IPv6/native-route, selector/sysctl or WDS/APCLI work without new evidence.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

