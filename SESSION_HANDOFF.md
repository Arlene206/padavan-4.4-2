# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- Active source/test baseline at this checkpoint: main SHA `b71f05658f9058a06700865c550c1bec9f95f7d3`; PID 1 ttyd status-aggregation matcher is normalized. The Process IAPP checker now also normalizes its multiline status-normalizer presence assertion, after the prior commit normalized only the ordering offsets.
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

1. Product/test baseline remains the source tree from `08b39b616c5e6e662b119026acf3b8e3a1e0dc13`; subsequent commits `dd3f14a`, `0076f6c` and `b71f056` changed source checkers and handoff/log records, not product C. Firewall first-errno preservation is validated by exact `dd3f14a` Firewall Startup run `52030565631` (PASS).
2. Process run `52031038732` on exact SHA `0076f6c3c9333a3a604efba353ca2e8ad6d04c2b` completed FAILED at step 129. The prior `0076f6c` patch normalized the ordering offsets but left the earlier `assert status_normalize in block` raw comparison; that raw assertion still rejected the multiline `wireless_restart_system_status()` call. This commit now normalizes both operands for the presence assertion. A source-order simulation against both current `restart_wifi_wl()` and `restart_wifi_rt()` bodies passed.
3. PID 1 notification queue run `52031319289` is attached to exact SHA `b71f05658f9058a06700865c550c1bec9f95f7d3` and was IN_PROGRESS at last poll. Its checker now normalizes the multiline ttyd result aggregation; the result must be checked independently.
4. This commit changes `scripts/check_process_lifecycle_integration.py` plus handoff/log only; no product C or C test source changed. Its path filter triggers a fresh full Process lifecycle run on the new exact SHA.
5. Other exact-parent `08b39b6` source-check failures remain for triage: SSH detached startup rollback (`52030405735`, `check_sshd_start_rollback.py:56`), networkmap signal lifecycle (`52030405531`, `check_networkmap_signals.py:507`), and detect_internet (`52030405813`, inline source-contract `ValueError`). Compare expected literals/offsets against current source before changing product code.
6. Local host tests NOT RUN. Current-source XY-C1 L3 NOT VERIFIED; L4 router hardware NOT VERIFIED.

## Verification boundary

- Exact `dd3f14a` Firewall Startup Stability run `52030565631` PASS.
- Process run `52031038732` on `0076f6c` FAILED at step 129 on the remaining raw IAPP normalizer-presence assertion; steps 130–153 were skipped. New exact-head Process run is required for this correction.
- PID 1 notification queue run `52031319289` on `b71f056` was IN_PROGRESS at last poll; this commit does not change its workflow or product inputs.
- Parent `08b39b6` SSH startup (`52030405735`), networkmap (`52030405531`) and detect_internet (`52030405813`) source checkers also failed and remain queued for independent triage.
- This slice changes the Process checker plus handoff/log only. Production source and C regression tree unchanged; local tests NOT RUN.
- Current-source XY-C1 L3 NOT VERIFIED; L4 NOT VERIFIED.
## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main`, then inspect push Actions attached to that exact SHA:
- Process Lifecycle Regression: confirm the normalized presence matcher and ordering check both pass, then inspect every step after 129; steps 130–153 were skipped on `0076f6c`.
- PID 1 notification queue run `52031319289` on `b71f056`: verify the ttyd aggregation matcher and the complete regression finish PASS.
- Continue inherited source-checker triage from product-source parent `08b39b6`, starting with SSH startup rollback, networkmap signal lifecycle, and detect_internet. Do not weaken runtime safety assertions.
- After inherited CI failures are closed, move to a distinct caller-backed P1 RC/PID 1 lifecycle defect in `REFACTOR_ROADMAP.md`. XY-C1 L3/L4 remain separate verification gates.
## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

