# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- This checkpoint starts from main SHA `4da56165dd1f6bf69cab5e1ea4e45b708ce8d33e`; read the live ref for the current HEAD.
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

1. The exact-head CI recovery on main SHA `4da56165dd1f6bf69cab5e1ea4e45b708ce8d33e` is complete for the workflows it triggered: AI handoff, six MiniUPnP regressions and 802.1x event-loop/RADIUS safety all PASS. The earlier exact-head IPv6 service-type workflow `52020271894` PASSed on source-equivalent SHA `2a989b435fc6f33a2fe42e39a07e861de6d09de1`; the docs-only descendants did not retrigger it.
2. A bounded source review of the current `net_wan6.c` startup/teardown, SIT route ownership, DHCPv6 start/stop and callback publication paths found no additional reproducible defect beyond the already fixed handoff items. Do not make speculative IPv6 edits or repeat the retained-lock audit.
3. Next actionable validation: complete the 802.1X boot rollback gate after the latest `services.c` errno-preservation correction `3ea12d62b405641ae14a974bebc45c30c8fe229d`. Its exact Process workflow run `52007686890` was CANCELLED; do not transfer the earlier passing Process run on `72e19af...` to this later source. This atomic checkpoint extends `wireless_auth_start_rollback_policy.c` and its checker to cover positive errno-style authenticator/radio cleanup results as well as negative statuses, triggering the Process lifecycle workflow again.
4. On SHA `3ea12d6...`, wireless DBDC cross-build `52007686804` and XY-C1 `52007686524` completed PASS; these results apply to that source tree only. The next exact-main Process and AI handoff results are still pending until Actions run for this checkpoint.
5. If the 802.1X policy and source-contract gates PASS, continue with the next distinct P1 network/router-state defect from `REFACTOR_ROADMAP.md`; do not re-audit the already closed WDS/APCLI restart slice without new evidence.

## Verification boundary

- Main SHA `4da56165dd1f6bf69cab5e1ea4e45b708ce8d33e`: exact-head AI handoff `52020462807`, MiniUPnP SSDP M-SEARCH `52020462795`, UDP framing `52020462804`, select descriptor bounds `52020462812`, NFQUEUE framing `52020463159`, network/lease input `52020462790`, options parser `52020462776`, and 802.1x event-loop/RADIUS `52020462793` all PASS.
- Main SHA `2a989b435fc6f33a2fe42e39a07e861de6d09de1`: IPv6 service-type checked-read run `52020271894` PASS; AI handoff `52020271885` FAILed only on the subsequently corrected missing literal phrase `one atomic main commit`. The docs-only descendant fixed the requirement, and its exact AI run PASSed above.
- Source commit `3ea12d62b405641ae14a974bebc45c30c8fe229d`: Wireless DBDC cross-build `52007686804` and XY-C1 `52007686524` PASS; Process workflow `52007686890` CANCELLED. This checkpoint adds C regression cases but does not claim those binaries ran locally; await the new exact-head Process job.
- No local Python checker or C regression was executed. No new production-source fix was justified by the bounded IPv6 review. No new MIPS firmware/TRX or physical-router result is claimed by this checkpoint.
- A PASS on an older SHA does not validate a newer source SHA. Check the workflows associated with the exact current main HEAD.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch the live `main` ref and inspect the exact-head Actions for this checkpoint, starting with:
- `Process inventory and lifecycle fail-closed regression` (includes `check_wireless_auth_rollback.py` and the GNU89/ASan/UBSan policy binary);
- `AI handoff documentation contract`.

Read any failed job logs. If PASS, continue to a separate P1 network/router-state task; if FAIL, fix the specific regression/checker issue without weakening the contract. Do not wait for PENDING work. Re-fetch main before every write and use one complete Git tree/commit plus a non-forced expected-SHA ref update.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

