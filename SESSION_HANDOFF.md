# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- Active source/test baseline before this checker correction: main parent SHA `ba5a3bc78aafcf560310736282ad783dcd6a3146` (documentation-only descendant of `dbc7bdb`). USB printer first-error capture is isolated across independent u2ec/lpd/p910nd stops; exact Process run `52034711451` on `dbc7bdb` reached the protected-listener checker and failed only because its APP_TTYD matcher omitted the production log's errno field. This commit corrects that matcher and checks both diagnostic arguments; exact-head rerun pending. Storage `52034017273` PASS; XY-C1 `52033300845` on USB production SHA `ff3e2ac` passed Build/TRX/artifact; DBDC `52033300944` attempt 2 was still in progress at last check.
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

1. USB printer first-errno production fix: `ff3e2ac758a887b85ccba04e9b61b2af7cb8669a`. It preserves the primary status+errno across each daemon stop, diagnostics, aggregate cleanup and transaction abort; the later per-daemon isolation follow-up clears errno before each independent u2ec/lpd/p910nd stop.
2. Storage hotplug checker correction: `93f9bdfc118a3540b3ca8bea60db7c8a23a52bd4`; exact Storage run `52034017273` PASS.
3. Process checker full-function extraction repair: `d374870e3eceb913f9049b4f111c7a66e582087a`; subsequent checker fixes in `dbc7bdb215facc46ac51e81c33f96c37bdfacb28` anchored to the actual `start_services_once(int is_ap_mode, int *fatal_rollback_status)` definition and compacted the SkipDBv2 diagnostic. Exact Process `52034711451` on `dbc7bdb` passed those assertions but failed later at line 4026 because APP_TTYD production logs `status=%d, errno=%d` while the checker expected status-only. This checker-only commit updates that diagnostic and asserts both log arguments; exact-head Process rerun required.
4. Dev-log rotation commit `c1e3b36e179f51d98b95a5cde8d30933aecac8f3` archived 101 complete dated records to `docs/dev-log/2026/12/part-086.md`. Exact AI handoff runs `52034471279` on `c1e3b36`, `52034711388` on `dbc7bdb`, and `52034983296` on `ba5a3bc` PASS.
5. XY-C1 production build run `52033300845` on USB printer source `ff3e2ac` passed Build XY-C1, TRX verification and artifact upload. L3 is verified for that exact production SHA; later commits in this checker/docs chain do not modify firmware product inputs.
6. DBDC workflow `52033300944` first failed only JCG-836PRO because upstream raw.githubusercontent.com returned repeated HTTP 503 while downloading `sys/queue.h`; retry attempt 2 had JCG-836PRO job `160889543014` IN_PROGRESS and JCG-Q10Pro job `160889545650` PASS at the last poll. Check retry to final state.
7. Physical-router L4 is NOT VERIFIED. Local compiled C/Python test execution NOT RUN; remote Actions are the available validation evidence.


## Verification boundary

- Prior exact PASS: Firewall `52030565631` (`dd3f14a`); PID1 `52031319289` (`b71f056`); SSH `52031583511` (`607bc9c`); networkmap `52031695061` (`1cf014c`); detect_internet `52032122213` (`0c7e043`); LLTD `52032343756` and ESRCH `52032343784` (`82d4b09`).
- Storage hotplug exact run `52034017273` on `93f9bdf` PASS.
- USB printer production SHA `ff3e2ac758a887b85ccba04e9b61b2af7cb8669a`: exact XY-C1 `52033300845` passed Build XY-C1, TRX verification and artifact upload; L3 VERIFIED for this exact SHA only.
- Process exact run `52034711451` on `dbc7bdb` FAILED at source-check step 129 / line 4026 on a stale APP_TTYD diagnostic matcher. Earlier IAPP function-selection and SkipDBv2 compact-token checks passed. This checker-only commit matches the actual status+errno diagnostic and validates both arguments; exact-head Process rerun pending.
- AI handoff `52034471279` on `c1e3b36`, `52034711388` on `dbc7bdb`, and `52034983296` on `ba5a3bc` PASS. Related MiniUPnP/HTTPD/802.1x and ESRCH runs on those exact docs/checker descendants PASS.
- DBDC matrix `52033300944` retry attempt 2: JCG-Q10Pro PASS; JCG-836PRO still IN_PROGRESS at last poll following an initial external HTTP 503. Physical router L4 NOT VERIFIED. Local C/Python full-suite NOT RUN.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main` and inspect the exact-head Process Lifecycle Regression triggered by this APP_TTYD checker correction. Confirm the status+errno diagnostic assertion passes and the checker advances through all remaining source contracts.
- Check DBDC workflow `52033300944` attempt 2; its only retried failure was the JCG-836PRO external `sys/queue.h` HTTP 503. Do not change source if the retry completes successfully.
- Once these gates close, continue a distinct caller-backed P1 task from `REFACTOR_ROADMAP.md`; do not repeat already-PASS PID1/SSH/networkmap/detect-internet audits.
- XY-C1 L3 is established only for USB production SHA `ff3e2ac`; physical-router L4 remains NOT VERIFIED.


## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

