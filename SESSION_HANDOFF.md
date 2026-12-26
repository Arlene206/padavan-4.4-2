# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- This checkpoint starts from main SHA `e64f40f57e1607030c7ff65b03b2c5f22d308a9d`; read the live ref for the current HEAD.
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

1. Exact-head SHA `e64f40f57e1607030c7ff65b03b2c5f22d308a9d` validates the new reserved WAN sysctl selector guard through the path-filtered WAN callback job up to later unrelated static-checker steps; inspect per-step summaries on the next check. Process inventory `52021802322`, WAN route operation status `52021802007`, HTTPD test prerequisites not yet complete, and the MiniUPnP packet suites listed below have run on this SHA.
2. Three exact-head workflows failed on source-checker spelling mismatches after their relevant GNU89 test steps:
   - DHCPv6 IA publication `52021801971` and WAN DHCP callback `52021802286`: `scripts/check_dhcp6c_start_presence.py:148` searched for the literal backslash+n sequence because its Python source contained `\\n`; the C source correctly has a real declaration newline. Changed the checker string to a real newline escape.
   - WAN IPv6 native route rollback `52021802050`: compacting the policy removes whitespace but retains C parentheses; the checker searched for `elseiffirst_status==0{` while the real compact form is `elseif(first_status==0){`. Corrected the matcher; policy code and regression binary were not changed.
3. Main SHA e64 exact-head passes: Process inventory `52021802322`, WAN route operation status `52021802007`, MiniUPnP SSDP M-SEARCH `52021802271`, select bounds `52021801992`, UDP framing `52021801952`, NFQUEUE framing `52021802013`, options parser `52021802029`, network/lease text `52021801966`, detect_link signal lifecycle `52021801981`, and 802.1x event-loop/RADIUS `52021802035`.
4. At last observation, HTTPD auth/security `52021801989`, XY-C1 `52021801996`, NVRAM transaction audit `52021802001`, wireless DBDC cross-build `52021801988`, and AI handoff `52021802627` were in progress. Do not transfer their results to later SHAs. XY-C1 must complete Build, TRX and artifact upload on the same source SHA for L3.
5. This correction changes only two source checkers plus this handoff/log. No production source or C tests changed here. Inspect the next exact-head reruns and continue the next independent P1 task rather than re-auditing the closed WAN IPv6, sysctl or interface-name slices.

## Verification boundary

- Main SHA `e64f40f57e1607030c7ff65b03b2c5f22d308a9d`: Process inventory `52021802322`, WAN route operation status `52021802007`, MiniUPnP SSDP M-SEARCH `52021802271`, select descriptor bounds `52021801992`, UDP framing `52021801952`, NFQUEUE `52021802013`, options parser `52021802029`, network/lease text `52021801966`, detect_link lifecycle `52021801981`, and 802.1x event-loop/RADIUS `52021802035` PASS.
- Same SHA failures: DHCPv6 IA publication `52021801971` and WAN DHCP callback `52021802286` failed only in `check_dhcp6c_start_presence.py:148` on an incorrectly double-escaped newline literal; WAN6 native route rollback `52021802050` failed only in the static checker because its compacted-source matcher omitted the actual parentheses. The related C/policy regressions executed before those checker failures; the DHCP generation regression explicitly printed PASS, and WAN6 identity policy printed PASS.
- Same SHA pending at capture: HTTPD auth/security `52021801989`, XY-C1 `52021801996`, NVRAM transaction audit `52021802001`, wireless DBDC cross-build `52021801988`, AI handoff `52021802627`.
- This commit is checker/handoff-only; no local execution is claimed. Rerun both DHCP gates and native route rollback on this exact SHA. Recheck the pending workflow results only for e64.
- No target firmware L3 or physical-router L4 claim is made here.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch the live `main` ref and inspect exact-head Actions for the checker correction:
- `DHCPv6 IA publication and delegated-prefix retry regression`;
- `WAN DHCP callback state stability regression`;
- `WAN IPv6 native route rollback regression`;
- `AI handoff documentation contract`.

Also refresh the e64-only pending HTTPD, XY-C1 Build/TRX/artifact, NVRAM and DBDC results. Read each failed job log. If the corrected checks pass, continue with a distinct P1 task from the roadmap; retain the no-repeat boundary for WAN IPv6, WAN sysctl and interface-name validation.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

