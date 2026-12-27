# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- Active source/test baseline at this checkpoint: main SHA `c1e3b36e179f51d98b95a5cde8d30933aecac8f3` (documentation-only descendant of the `93f9bdf` checker baseline). Process checker uses brace-aware C extraction; its exact `d374870` run exposed that the generic `start_services_once(` token matched a preceding comment, followed by a whitespace-compacted SkipDBv2 matcher retaining spaces inside a C string literal. Both checker-only defects are corrected in the current change. Storage hotplug exact run `52034017273` on `93f9bdf` PASS. Log overflow was repaired and AI handoff contract run `52034471279` on `c1e3b36` PASS.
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

1. The USB printer first-errno production fix is in `ff3e2ac758a887b85ccba04e9b61b2af7cb8669a`. It preserves the primary status+errno across each daemon stop, diagnostics, aggregate cleanup and transaction abort.
2. Storage hotplug checker fix is in `93f9bdfc118a3540b3ca8bea60db7c8a23a52bd4`; exact Storage run `52034017273` PASS.
3. Process checker fix `d374870e3eceb913f9049b4f111c7a66e582087a` repaired the SkipDBv2 full-function extraction. Its exact run `52033876191` then revealed two additional checker defects: the generic signature search matched a doc comment before the C function, and the compact SkipDBv2 matcher retained whitespace inside a diagnostic string. Both are addressed in the current checker change; exact-head Process rerun is required.
4. Development-log rolling rotation commit `c1e3b36e179f51d98b95a5cde8d30933aecac8f3` archived 101 complete records into `docs/dev-log/2026/12/part-086.md`; exact AI handoff contract `52034471279` on that SHA PASS.
5. XY-C1 workflow `52034017257` on `93f9bdf` passed host checks, but Build XY-C1, TRX verification and artifact upload were skipped by the firmware-input detector. This is host-only evidence, not L3.
6. Earlier DBDC matrix `52033300944` had a JCG-836PRO cross-build failure caused by upstream HTTP 503 fetching `sys/queue.h`; inspect whether its parent has completed before retrying only that failed matrix job.
7. Local C/Python test execution NOT RUN. Actual MIPS/uClibc firmware L3 and physical-router L4 NOT VERIFIED.


## Verification boundary

- Firewall exact `dd3f14a` `52030565631` PASS; PID1 exact `b71f056` `52031319289` PASS; SSH exact `607bc9c` `52031583511` PASS; networkmap exact `1cf014c` `52031695061` PASS; detect_internet exact `0c7e043` `52032122213` PASS.
- LLTD daemon lifecycle `52032343756` and service-lifecycle ESRCH `52032343784` PASS on `82d4b09`.
- Targeted MiniUPnP, LLTD, storage lease, AI handoff, M-SEARCH, options, select, UDP framing, HTTPD and 802.1x suites on `f2e9a97` PASS.
- Exact Storage hotplug `52034017273` on `93f9bdfc118a3540b3ca8bea60db7c8a23a52bd4` PASS.
- Exact Process `52033876191` on `d374870e3eceb913f9049b4f111c7a66e582087a` FAILED step129 on checker false positives. Both the function-signature anchor and compact diagnostic token are corrected in the current commit; next run must pass the full Process source contract.
- Exact XY-C1 `52034017257` on `93f9bdf`: host checks PASS; Build/TRX/artifact steps SKIPPED, so L3 not verified.
- Exact AI handoff `52034471279` on `c1e3b36e179f51d98b95a5cde8d30933aecac8f3` PASS after lossless dev-log rotation. Local C/tests NOT RUN; hardware L4 NOT VERIFIED.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main` and inspect Actions for that exact SHA:
- Confirm the Process source checker passes with the full function-definition signature and compact SkipDBv2 diagnostic token. The preceding exact failure was checker-only: a doc-comment match plus whitespace mismatch in a compacted string literal.
- Confirm AI handoff validation remains green after the `part-086` archive rotation.
- After Process validation, continue one distinct caller-backed P1 task from the whole-repository roadmap. Do not repeat already-PASS PID1/SSH/networkmap/detect-internet audits. Revisit the DBDC JCG-836PRO external-503 matrix only if its parent has completed; rerun only the failed job.
- Physical router L4 remains separate; no current-source XY-C1 L3 result is claimed.


## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

