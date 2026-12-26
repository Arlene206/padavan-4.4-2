# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- This checkpoint starts from main SHA `229ee33fba2174d5371995bae0c6f6262596181e`; read the live ref for the current HEAD.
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

1. Exact-head SHA 229ee33fba2174d5371995bae0c6f6262596181e: AI handoff 52023431986, HTTPD 52023431938, LLTD lifecycle 52023431859, MiniUPnP options 52023431923, SSDP 52023431881, network/lease 52023431933, UDP 52023431850, NFQUEUE 52023431866, and select bounds 52023431848 PASS. DHCPv6 IA 52023431975 and WAN callback 52023431883 passed C regressions, then failed at line 505 because the checker expected two occurrences of unlock_errno=unlock_status!=0?(errno>0?errno:EIO):0; while current code has four: stale-generation, settings-snapshot failure, non-DHCPv6 callback and final callback cleanup. Current commit expects all four and pins error handling/order for the two additional early exits.
2. Process lifecycle run 52023431885 on 229 was in progress at SmartDNS process-state/stop-postcondition after four preceding checks completed; poll exact run and inspect any failure. 802.1x run 52023431931 was in progress at RADIUS subattribute bounds.
3. Parent b206: AI, HTTPD, MiniUPnP UDP/NFQUEUE/network/select/SSDP/options and 802.1x all PASS; DHCP/WAN passed C tests but failed the later unlock-count assertion fixed here. Parent 3244 Process failed at the RStats status/errno matcher, corrected in 229.
4. XY-C1 run 52022778343 on production SHA 5a9ac680a34288f2655aec72c93b72ee804d404e failed at Build XY-C1; TRX/artifact were skipped. Inspect its Build job log and classify source vs infrastructure. No firmware L3 result exists.
5. This commit only extends DHCP checker contracts plus handoff/log. No production C/test code or local test changes. Keep completed WAN IPv6/native-route, WAN selector/sysctl and WDS/APCLI slices closed absent new evidence.

## Verification boundary

- Main SHA 229ee33fba2174d5371995bae0c6f6262596181e: AI 52023431986, HTTPD 52023431938, LLTD 52023431859, MiniUPnP options 52023431923, SSDP 52023431881, network/lease 52023431933, UDP 52023431850, NFQUEUE 52023431866, and select 52023431848 PASS.
- Same SHA: DHCPv6 IA 52023431975 and WAN callback 52023431883 C regressions passed, but checker failed because it expected two callback unlock errno assignments; production has four paths. Extended in this commit.
- Same SHA Process inventory 52023431885 was in progress at SmartDNS after four completed checks; 802.1x 52023431931 was in progress at RADIUS subattribute bounds.
- XY-C1 run 52022778343 on production SHA 5a9ac680a34288f2655aec72c93b72ee804d404e failed at Build XY-C1; TRX/artifact did not run. No firmware L3/L4 claim.
- This is checker/handoff-only. No local test execution is claimed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live main and inspect exact-head Actions for this checker update:
- DHCPv6 IA publication and WAN DHCP callback: verify all four unlock-errno paths and new early-exit ordering assertions.
- Process inventory/lifecycle run 52023431885: inspect completion/failure after SmartDNS.
- 802.1x run 52023431931: inspect RADIUS subattribute and remaining signal/FD_SET regressions.
- XY-C1 Build log from run 52022778343 on production SHA 5a9ac680a34288f2655aec72c93b72ee804d404e; classify failure and require Build+TRX+artifact on one SHA for L3.

Read failed logs. Continue distinct P1 caller-backed startup/lifecycle work without repeating completed WAN/IPv6/interface/WDS slices.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

