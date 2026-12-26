# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- Active source/test baseline at this checkpoint: main SHA `45ea3931645e997502f35629b1f590d97a8d6b88`; fetch live `main` on takeover because this commit changes a CI source checker and handoff/log records only.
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

1. Parent main SHA `45ea3931645e997502f35629b1f590d97a8d6b88` fixed the IAPP call matcher and progressed exact-head Process Inventory run `52027273161` through firmware-update, RC logger, DHCP/PPP and USB modem removal contracts.
2. Process run `52027273161` passed all preceding checks through the USB modem removal source contract, then failed at `scripts/check_process_lifecycle_integration.py:2157`. The stale checker expected `errno = wan_reconnect_status;`, then separate `else if (!errno)` and `errno = EIO;` branches. Production correctly derives a stable `wan_reconnect_errno` using `wan_reconnect_status > 0 ? wan_reconnect_status : (errno > 0 ? errno : EIO)`, assigns it to errno before logging, restores it after the diagnostic with `rc_service_lifecycle_restore_errno()`, and returns failure. This commit updates the contract to assert the real fallback/capture/log/restore order rather than the obsolete inline-error form.
3. All 154 workflow steps had completed when run `52027273161` failed at step 128 `Verify shared-library and RC integration boundaries`; subsequent steps 129–152 are separate following regressions and were skipped after the failure.
4. Exact SHA `45ea393` PASS: MiniUPnP UDP `52027273225`, MiniUPnP select `52027273244`, 802.1x `52027273238`, NFQUEUE `52027273177`, HTTPD `52027273184`, AI handoff `52027273171`, options `52027273263`, SSDP `52027273257`, MiniUPnP network/lease `52027273243`, LLTD `52027273250`, and service ESRCH race `52027273203`.
5. XY-C1 source-equivalent L3 evidence remains successful on ancestor SHA `2d27400f63b4b92569e9291b085f09e88dc4f9bf`: DUID staging, RC helper include-scope, firmware Build, TRX verification and artifact upload PASS. Later commits through `45ea393` are checker/workflow/handoff/log-only; exact full-tree SHA `45ea393` did not run XY-C1. L4 physical router/hardware remains NOT VERIFIED.
6. This follow-up changes one Python checker plus handoff/log only. No production C changes. No local checkout/test execution is available.

## Verification boundary

- Exact SHA `45ea3931645e997502f35629b1f590d97a8d6b88`: Process Inventory `52027273161` FAILED at step 128, line 2157, because checker expected the obsolete errno fallback structure. The previous source/C regression assertions in the same step passed until this stale matcher.
- Same SHA PASS: MiniUPnP UDP `52027273225`, MiniUPnP select `52027273244`, 802.1x `52027273238`, NFQUEUE `52027273177`, HTTPD `52027273184`, AI handoff `52027273171`, options `52027273263`, SSDP `52027273257`, MiniUPnP network/lease `52027273243`, LLTD `52027273250`, and service ESRCH race `52027273203`.
- Current commit updates only Process checker and handoff/log; local tests NOT RUN. It must be revalidated on exact SHA and then the skipped later regressions 129–152 must execute.
- XY-C1 source-equivalent Build/TRX/artifact PASS on ancestor `2d27400`; this is qualified L3 evidence, not exact full-tree `45ea393` validation. L4 NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main`, then inspect push Actions whose `head_sha` exactly matches it:
- Process Inventory: confirm USB reconnect failure now validates the explicit errno fallback, pre-log errno assignment, diagnostic and post-log errno restore; inspect any next source-contract failure from the full log.
- Reach and pass the remaining Process workflow regressions 129–152 (BusyBox procps, xl2tpd, xupnpd, wireless restart/system-status and final lifecycle checks); do not treat step128 alone as the full workflow.
- After the Process workflow is green, continue the next distinct caller-backed P1 startup/service-lifecycle task from the roadmap without reopening already-covered PID-file, WAN IPv6 or completed wireless slices.
- XY-C1 L3 remains source-equivalent Build/TRX/artifact PASS on ancestor `2d27400`; L4 stays open until router hardware validation.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

