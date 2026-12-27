# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- Active source/test baseline at this checkpoint: main SHA `82d4b0925c9f7cb4c863ea5c1c8cb0e178b26cc0`; PID1, SSH, networkmap and detect_internet exact-head regression runs PASS on their respective SHAs. LLTD daemon lifecycle and service-lifecycle ESRCH race runs both PASS on `82d4b09`. Process run `52032343792` on `82d4b09` passed the LLTD contract, then failed step129 on the next raw multiline matcher for rstats rollback; this slice normalizes that rstats source-order contract.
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

1. Product-source baseline remains `08b39b616c5e6e662b119026acf3b8e3a1e0dc13`; descendants through `82d4b09` changed only source checkers/docs. Firewall, PID1, SSH, networkmap and detect_internet exact-head regressions have PASS evidence on their respective commits.
2. LLTD daemon lifecycle (`52032343756`) and service-lifecycle ESRCH race (`52032343784`) both PASS on exact `82d4b0925c9f7cb4c863ea5c1c8cb0e178b26cc0`.
3. Process run `52032343792` on exact `82d4b09` completed FAILED at step129 after 127 preceding checks passed. The LLTD multiline rollback matcher from `82d4b09` passed. The next raw checker match at `scripts/check_process_lifecycle_integration.py:3768` could not find `optional_daemon_rollback_failed_start("rstats", start_status, start_errno)` because `start_rstats_enabled_unlocked()` wraps the call across lines. This commit moves launch, errno, diagnostic and rollback offsets to the existing whitespace-compacted source body.
4. No production C changed in this slice. Require exact-head Process rerun to advance past step129 and execute the remaining integration steps.
5. A distinct USB printer stop-result errno-preservation issue is under review; no production change is included until its caller/result contract is fully confirmed.
6. Local tests NOT RUN. Current-source XY-C1 L3 NOT VERIFIED; physical router L4 NOT VERIFIED.
## Verification boundary

- Firewall Startup Stability exact `dd3f14a` run `52030565631` PASS.
- PID1 exact `b71f056` run `52031319289` PASS.
- SSH detached startup rollback exact `607bc9c` run `52031583511` PASS.
- Networkmap signal lifecycle exact `1cf014c` run `52031695061` PASS.
- Detect_internet exact `0c7e043` run `52032122213` PASS.
- LLTD daemon lifecycle run `52032343756` and service-lifecycle ESRCH race run `52032343784` PASS on exact `82d4b09`.
- Process exact `82d4b09` run `52032343792` FAILED at step129 on the rstats multiline rollback token; the LLTD matcher passed. This commit normalizes the next call sequence, exact-head rerun required.
- This slice updates the Process checker plus handoff/log only; production sources and C tests unchanged. Local tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main`, then inspect exact-head Actions:
- Process Lifecycle Regression: confirm the compact rstats launch/errno/log/rollback matcher passes on the new SHA; then inspect every downstream step after 129.
- LLTD daemon lifecycle and service-lifecycle ESRCH race are PASS on exact `82d4b09`; do not repeat those runs.
- Continue the USB printer stop-result review only after confirming caller reliance on errno; if fixing it, save `service_lifecycle_result_errno(result, errno)` before logging, restore errno after log, and extend the Process source contract.
- Once Process checker gates are clear, return to a distinct caller-backed P1 RC/service/network defect from `REFACTOR_ROADMAP.md`. XY-C1 L3/L4 remain separate gates.
## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

