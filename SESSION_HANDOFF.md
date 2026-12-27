# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development target: `main` only.
- Current `main`: `9e3723f162cbe5f95e3747b7afb1135dfcd5c5f7`. Re-fetch live ref before every write.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only forever.
- Legacy PR #1 is already merged; do not repeat that audit.
- Process PID-file fail-closed #52056641236 PASS and inventory #52056641271 PASS on source SHA `762c234324a662f90120acdaa5c07237f5ccb55c`; DNSMasq #52056641239 PASS on the same SHA.
- Shadowsocks source/test commit `762c234324a662f90120acdaa5c07237f5ccb55c` fixed two real status-masking paths in `ss-rules`; checker correction `7282685d970b81e067e12b86fdaf4363f26a3710`. Exact Shadowsocks #52056718065 PASS and HTTPD #52056718049 PASS on `728268...`. The first Shadowsocks run failed only at a checker variable-order mistake; corrected before the passing run.
- DHCPv6 lifecycle source/test commit `85a765334f9886bbdb79dbe6f243948d064f71c5` prevents Release Reply/MRC-timeout completion from exiting before retained IA kernel-cleanup timers drain. Checker follow-ups: `3145c38c21e752157eb8c3b4cb683be16efe8978`, `015a8f9fb920b037a8d0cb99e538e3e1a2e34868`, `dc3f25920c4526d9935bb8ee1816df9343075b86`, and current `9e3723f162cbe5f95e3747b7afb1135dfcd5c5f7`.
- Exact DHCPv6 IA #52057403823 PASS and HTTPD Authentication/Security #52057403816 PASS on current main SHA `9e3723f...`; the host job compiled and ran GNU89 `-Werror`, ASan/UBSan policy tests, then passed signal, startup and IA source-contract checks.
- On source SHA `85a7653...`: Process inventory #52057221982 PASS; WAN DHCP callback #52057222167 PASS; udhcpc script status #52057222149 PASS; DHCPv6 script retry #52057222098 PASS; DHCPv6 config durability #52057221951 PASS; USB/storage hotplug #52057222047 PASS. XY-C1 #52057222101 remained IN_PROGRESS at Build; NVRAM #52057221994 remained IN_PROGRESS at raw ioctl/kernel caller audit. Older XY-C1 #52056641281 on `762c234...` also remained IN_PROGRESS at Build.
- No local checkout/toolchain is available; local tests are NOT RUN. Firmware L3 is NOT VERIFIED until exact-source Build/TRX/artifact pass. Physical-router hardware L4 remains NOT VERIFIED.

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

The DHCPv6 Release/IA cleanup exit race is fixed and its current exact-head host workflow is PASS.

- Before the fix, `client6_timo()` and `client6_recvreply()` called non-forced `check_exit(0)` after a Release event timed out or completed. That gate checked shutdown signal/event state but not the IA list. If `remove_ia()` retained an IA while kernel address/prefix deletion retried, the final Release event could exit before the cleanup timer ran.
- `check_exit(0)` now requires `dhcp6c_ia_shutdown_ready(client6_has_pending_ia_cleanup(), !TAILQ_EMPTY(&client6_config.event_list))`; the callback returns to the main loop while IA cleanup is pending, allowing shutdown to finish only after both IAs and Release events drain.
- The IA policy test explicitly covers Release completion with pending IA cleanup; both IA and signal source checkers require the guard.
- Do not re-audit completed DHCPv6 callback errno, DUID cleanup, malformed IA lifetime, per-prefix retry, timer traversal or script retry work without new evidence.

Next independent work: inspect the remaining DHCPv6 teardown edge around `release_all_ia()` / `prepare_iaevent(DHCP6S_RELEASE)`. Determine whether allocation/authentication preparation failure can leave a remote binding active without a recoverable retry, while preserving immediate local kernel cleanup. Reproduce it in a focused test before changing production behavior; do not assume the ignored return is a bug.

## Verification boundary

- Current main `9e3723f162cbe5f95e3747b7afb1135dfcd5c5f7`: DHCPv6 IA #52057403823 PASS; HTTPD #52057403816 PASS.
- Shadowsocks status propagation #52056718065 PASS on source/test lineage `762c234...` with checker correction `728268...`. Process fail-closed #52056641236, Process inventory #52056641271, DNSMasq #52056641239 and HTTPD #52056641233 PASS on exact `762c234...`.
- Additional exact `85a7653...` runs PASS: Process inventory #52057221982, WAN DHCP callback #52057222167, udhcpc script status #52057222149, DHCPv6 script retry #52057222098, DHCPv6 config durability #52057221951 and storage hotplug #52057222047.
- Pending at last poll: XY-C1 #52057222101 on `85a7653...` at Build; NVRAM #52057221994 on `85a7653...` at raw ioctl/kernel caller audit; older XY-C1 #52056641281 on `762c234...` at Build. Continue independent work rather than waiting.
- Earlier DHCPv6 runs #52057222173, #52057247227, #52057292690 and #52057379852 failed while the signal source checker's function-boundary/newline matching was being corrected. Final exact-head #52057403823 on `9e3723f...` passed every step; do not carry those earlier checker failures forward as current failures.
- Local tests NOT RUN. No MIPS/uClibc firmware L3 or physical-router L4 claim without exact-head evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

1. Fetch live `main`, frozen backup ref and exact-head Actions once; do not repeat the full startup audit.
2. Recheck XY-C1 #52057222101 and NVRAM #52057221994 on `85a7653...`, plus older XY-C1 #52056641281 on `762c234...`. Record Build/TRX/artifact outcomes; no L3 claim unless all required target steps passed.
3. Continue the focused `release_all_ia()` / `prepare_iaevent()` teardown investigation above. Implement only if a concrete, testable failure mode is confirmed.
4. Keep atomic source→test→commit→exact-SHA Actions loops. If an Action is pending, continue another independent task. Update this handoff and the newest-first dev log when materially changed.

No firmware L3 or hardware L4 claim without exact-SHA build artifacts or physical-router evidence.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

