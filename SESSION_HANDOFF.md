# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- This checkpoint starts from main SHA `699c74aea970ad6e05fef8d3cf10ff9af5f0030c`; read the live ref for the current HEAD.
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
   - The current commit fixes the remaining IPv6 teardown presence-call matcher and the exact AI checkpoint wording.

7. Callback retained-lock audit:
   - Existing fault-injection coverage in `dhcp6c_callback_generation.c` addresses retained descriptor reuse, unowned poison rejection, failed-unlink lock retention, waiter exclusion and successful generation recovery.
   - No further retained-lock defect was established in the prior investigation. Do not repeat it without new source or CI evidence.

## Active task

1. Exact-head Actions on main SHA `699c74aea970ad6e05fef8d3cf10ff9af5f0030c`: AI handoff `52022506508`, HTTPD authentication/security `52022506423`, 802.1x event-loop/RADIUS `52022506342`, MiniUPnP NFQUEUE `52022506432`, network/lease text `52022506484`, SSDP M-SEARCH `52022506503`, options parser `52022506412`, UDP framing `52022506426`, and select bounds `52022506472` PASS. DHCPv6 IA publication `52022506382` and WAN DHCP callback `52022506439` passed their GNU89 policy binaries, including detached-daemon rollback and callback-generation tests, but failed at `check_dhcp6c_start_presence.py:335` with `NameError: function_body is not defined`. Current commit adds a comment/string-aware C function-body extractor for the existing environment-clear and callback-body checks.
2. Parent fb1 exact-head Process inventory `52022307474` passed numerous lifecycle binaries and policy tests before failing the checker `check_optional_app_start_status.py:155`: production boot startup now aggregates DNS Forwarder with `rc_service_start_status_with_errno(start_status, dnsforwarder_start_status, dnsforwarder_start_errno)`, while the checker still required the previous two-argument helper. Current commit checks the captured errno and the three-argument aggregate call.
3. Parent fb1 XY-C1 run `52022307469` passed the firmware stop policy binary and prior auth-stop checks, then failed at `check_firmware_update_notification.py:579`: production `flash_firmware()` restores the first stop errno through `rc_service_lifecycle_restore_errno(saved_errno > 0 ? saved_errno : EIO)`; the checker expected direct assignment. Current commit aligns that final assertion. XY-C1 Build/TRX/artifact did not execute on fb1.
4. Current commit is checker-only plus handoff/log. No production C/test code changed and no local Python/C execution is claimed. Exact-head DHCPv6 IA, WAN callback, Process lifecycle, XY-C1 (including Build/TRX/artifact), and AI handoff must validate the resulting SHA. Continue another independent P1 task while workflows are pending.
5. Production WAN interface-name fix remains in main: `wan_ifname_copy()` rejects virtual sysctl selectors `all` and `default`; e64 WAN callback job `52021802286` ran that GNU89 regression successfully before later checker failures. Do not repeat the completed WAN IPv6, native-route, WAN interface-name/sysctl or WDS/APCLI audit slices absent new evidence.

## Verification boundary

- Main SHA `699c74aea970ad6e05fef8d3cf10ff9af5f0030c`: AI handoff `52022506508`, HTTPD `52022506423`, 802.1x event-loop/RADIUS `52022506342`, MiniUPnP NFQUEUE `52022506432`, network/lease text `52022506484`, SSDP M-SEARCH `52022506503`, options parser `52022506412`, UDP framing `52022506426`, and select bounds `52022506472` PASS.
- Same SHA: DHCPv6 IA `52022506382` and WAN DHCP callback `52022506439` FAILed at a checker-only `NameError` because `function_body()` was referenced but not defined. The preceding GNU89 C policy regressions printed PASS.
- Parent fb1 SHA: Process inventory `52022307474` FAILed after many earlier regression steps passed, at the DNS Forwarder checker which expected the obsolete two-argument aggregate helper. XY-C1 `52022307469` FAILed after the firmware stop policy binary passed, at the stale direct-errno assertion for the UPnP/services stop failure. Firmware Build/TRX/artifact did not run.
- The present commit updates these three checkers only. Its exact-head DHCPv6, WAN callback, Process, XY-C1 Build/TRX/artifact and AI handoff results are still pending until Actions run. No local C/Python tests, firmware L3 artifact, or physical-router L4 result is claimed.
- A PASS on an older SHA does not validate a newer source SHA. Check Actions associated with the exact current main HEAD.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch the live `main` ref and inspect exact-head Actions for this checker correction:
- `DHCPv6 IA publication and delegated-prefix retry regression` and `WAN DHCP callback state stability regression` — confirm the new C-function extractor enables all source contracts to complete.
- `Process inventory and lifecycle fail-closed regression` — confirm the DNS Forwarder errno-aware start aggregation matcher.
- `XY-C1 Firmware Validation` — confirm the UPnP/services errno matcher, then require Build XY-C1, TRX verification and artifact upload on the same production SHA.
- `AI handoff documentation contract`.

Read failed logs. If these gates pass, continue a distinct P1 source-backed roadmap task; keep the completed WAN IPv6/interface/sysctl and WDS/APCLI slices closed absent new evidence.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

