# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- Active source/test baseline at this checkpoint: main SHA `0076f6c3c9333a3a604efba353ca2e8ad6d04c2b`; the Process checker’s multiline IAPP status-normalizer contract is repaired. This slice fixes the PID 1 notification checker’s equivalent multiline ttyd status-aggregation matcher.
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

1. Product/test baseline remains the source tree from `08b39b616c5e6e662b119026acf3b8e3a1e0dc13`; later commits `dd3f14a` and `0076f6c` only changed checkers and handoff/log records. The runtime firewall first-errno preservation fix is validated by Firewall Startup Stability run `52030565631` on exact SHA `dd3f14a` (PASS).
2. The Process lifecycle IAPP normalizer checker failure from parent `08b39b6` is corrected in `0076f6c`. Exact Process run `52031038732` is attached to `0076f6c3c9333a3a604efba353ca2e8ad6d04c2b` and was IN_PROGRESS at the last check; it must complete the full run, including steps 129–153 skipped on the parent.
3. PID 1 notification queue run `52030405708` on the same product-source baseline failed only in the final inline Python source contract at line 449. The checker's raw `services_once.index()` could not match the multiline `rc_service_start_status_with_errno()` call in `start_services_once()`. Production captures the ttyd start/stop errno and aggregates the status; the source-order checker is now changed to use a whitespace-normalized view while retaining raw diagnostic/errno assertions.
4. The PID 1 checker fix and updated checkpoint are committed together in this follow-up; no product C changed. The workflow file itself is a push-path trigger, so inspect its new exact-head Actions run.
5. Other exact-parent `08b39b6` source-check failures remain for separate triage: SSH detached startup rollback (`52030405735`, `check_sshd_start_rollback.py:56`), networkmap signal lifecycle (`52030405531`, `check_networkmap_signals.py:507`), and detect_internet (`52030405813`, final inline source-contract `ValueError`). These have not been proven to be product-code failures; compare each expected token with the live source before changing code.
6. Local tests NOT RUN. Current-source XY-C1 L3 NOT VERIFIED; L4 router hardware NOT VERIFIED.

## Verification boundary

- Exact `dd3f14a` Firewall Startup Stability run `52030565631` PASS.
- Exact current-head Process run `52031038732` on `0076f6c` was IN_PROGRESS at last poll; its full downstream step sequence must finish before the umbrella is called PASS.
- Parent `08b39b6` PID 1 notification run `52030405708` failed at the final Python source matcher (line 449) after earlier C regression/source assertions passed. The corrected workflow matcher in this commit normalizes the multiline ttyd aggregation call; new exact-head run required.
- Parent `08b39b6` SSH startup (`52030405735`), networkmap (`52030405531`) and detect_internet (`52030405813`) source checks also failed and remain queued for independent triage.
- This slice changes the PID 1 workflow checker plus handoff/log only. Product source and tests unchanged; local tests NOT RUN.
- Current-source XY-C1 L3 NOT VERIFIED; L4 NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main`, then inspect Actions attached to that exact SHA:
- PID 1 notification queue stability: confirm the normalized ttyd stop-capture → diagnostic → status-aggregation order check passes.
- Process lifecycle run `52031038732` must complete on exact head `0076f6c`; inspect step 129 onward and repair the first real checker/runtime failure.
- Continue exact-parent `08b39b6` checker triage, starting with SSH startup rollback, networkmap signal lifecycle, and detect_internet. Compare each failed literal/offset against current source; preserve the fail-closed runtime behavior.
- Once those inherited validation failures are closed, continue a distinct caller-backed P1 RC/PID 1 lifecycle defect from `REFACTOR_ROADMAP.md`. XY-C1 L3/L4 remain separate gates.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

