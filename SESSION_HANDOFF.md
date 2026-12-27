# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- Active source/test baseline at this checkpoint: parent main SHA `42216747759c87ce0faf5b1d56b7b99f492f358a`; this checker-only follow-up updates the expected startup-rollback call count after adding the MD5-read rollback branch. Fetch live `main` and exact-head Actions on takeover.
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

1. Exact parent `42216747759c87ce0faf5b1d56b7b99f492f358a` introduces `smartdns_read_dnsmasq_md5()` and status-preserving call sites in runtime snapshot, startup rollback and stop preservation.
2. Exact-head DNSMasq lifecycle run `52029321712` FAILED at step 3, `scripts/check_smartdns_dnsmasq_config.py:468`: the checker expected 11 calls to `smartdns_start_config_rollback`, but the new startup digest-error branch correctly adds a twelfth. The same checker now explicitly asserts the new digest failure rollback diagnostic and expects 12 calls; no production behavior or regression coverage is changed by this follow-up.
3. Exact-head full Process workflow `52029321631` was IN_PROGRESS at step 4/153, Process lifecycle inventory `52029321704` was IN_PROGRESS, and XY-C1 firmware validation `52029321652` was IN_PROGRESS at dependency installation. Other Actions for this head were queued/running; don't mark them PASS until complete.
4. The DNSMasq shell regression on `4221674` did execute successfully through the new digest helper success/status/malformed-output checks, full-loader status-76 propagation, one-shot br0, NVRAM and failure rollback output. The only failure was the stale count assertion at step 3.
5. Ancestor `7db3874` Process run `52028274914` had failed at the 802.1x source checker; exact compact text was independently confirmed in its source. The current full Process run `52029321631` is the authoritative rerun.
6. Current L3 target build is running on production source SHA `42216747759c87ce0faf5b1d56b7b99f492f358a`; historical source-equivalent Build/TRX evidence on `2d27400` is not current. L4 hardware NOT VERIFIED. Local tests NOT RUN.

## Verification boundary

- Exact `4221674` DNSMasq lifecycle `52029321712` FAILED at step 3 only: checker expected 11 rollback calls while source correctly contains 12 after the new digest failure rollback branch. The checker-only correction is this commit.
- Exact `4221674` full Process workflow `52029321631` in progress at step 4/153; Process inventory `52029321704` in progress; XY-C1 `52029321652` in progress at dependency setup.
- Runtime SmartDNS shell tests on `4221674` passed up through md5 status 75, malformed digest EIO, full-loader status 76, br0 status 74 and remaining runtime snapshot regressions; only the Python checker count failed.
- Ancestor `7db3874` Process 802.1x source-check failure not reproduced from exact file blobs; current full Process rerun pending.
- Current exact-source L3 build pending; L4 NOT VERIFIED; no local run claimed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main` and inspect its exact-head Actions:
- Require DNSMasq lifecycle to pass the updated 12-call startup rollback assertion and the digest-error-specific diagnostic matcher.
- Poll full Process run through all 153 steps, including SmartDNS lifecycle/source checker, previous 802.1x gate, procps/xl2tpd/xupnpd and wireless checks.
- Poll exact-source XY-C1 through Build, TRX verification and artifact upload; if any stage fails, inspect logs.
- After P0 exact-SHA gates settle, continue a new caller-backed P1 service/startup defect from `REFACTOR_ROADMAP.md`; L4 hardware remains unverified.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

