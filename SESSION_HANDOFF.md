# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- Active source/test baseline at this checkpoint: main SHA `a17cdcf65f05624db11a64930a6e1266c8cff29b`; fetch live `main` on takeover because this commit changes a CI source checker and handoff/log records only.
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

1. Main parent SHA `a17cdcf65f05624db11a64930a6e1266c8cff29b` includes the compacted WAN rollback token, the compacted VPN lease-clear diagnostic, and the valid Samba checker literal. On this exact SHA, WAN DHCP callback run `52025395788` PASS and VPN server lifecycle run `52025395725` PASS.
2. Process inventory run `52025395801` on SHA `a17cdcf` passed the preceding 127 workflow steps, including scanner fault injection, procfs/PID identity, service lifecycle, startup/rollback, storage and daemon regressions. Step 128 `Verify shared-library and RC integration boundaries` failed before executing the checker because `scripts/check_process_lifecycle_integration.py:4304` had an unterminated Python string in the RStats lock-release diagnostic matcher. The checker compares a whitespace-compacted C function body, so the expected text must also be compacted. This commit fixes that exact matcher and closes its Python expression.
3. Same SHA PASS: AI handoff `52025395761`, Service lifecycle ESRCH race `52025395830`, LLTD lifecycle `52025395769`, HTTPD `52025395872`, 802.1x `52025395751`, workflow-size guard `52025395736`, and MiniUPnP network/lease `52025395709`, options `52025395748`, UDP `52025395763`, NFQUEUE `52025395796`, select `52025395798`, and SSDP bounds `52025395754`.
4. The prior checker correction at line 2561 (Samba matcher) is confirmed by the current Process run reaching step 128; that syntax error is resolved. The RStats matcher is the next Python parse error and is now fixed.
5. XY-C1 run `52024680368` remains on ancestor SHA `2d27400f63b4b92569e9291b085f09e88dc4f9bf`: DUID staging and RC helper include-scope steps 16 and 28 PASS; Build step 57 was still in progress at last poll, TRX step 58 and artifact step 59 pending. Do not infer L3 success for current main.
6. This follow-up changes one CI checker plus handoff/log only. No production C changed. No local checkout or local tests were available; exact-head Process revalidation is pending. MIPS firmware L3 and router/hardware L4 remain unverified.

## Verification boundary

- Exact SHA `a17cdcf65f05624db11a64930a6e1266c8cff29b`: WAN DHCP callback `52025395788` PASS; VPN server lifecycle `52025395725` PASS; AI handoff `52025395761` PASS; Service lifecycle ESRCH race `52025395830` PASS; LLTD lifecycle `52025395769` PASS; HTTPD `52025395872` PASS; 802.1x `52025395751` PASS; workflow-size `52025395736` PASS; MiniUPnP network/lease `52025395709`, options `52025395748`, UDP `52025395763`, NFQUEUE `52025395796`, select `52025395798`, and SSDP bounds `52025395754` PASS.
- Same SHA Process inventory `52025395801` FAIL only at step 128 because of the unterminated Python RStats matcher in `check_process_lifecycle_integration.py:4304`; all preceding workflow steps 1–127 passed. This commit repairs the checker; its new exact-head run is pending.
- XY-C1 run `52024680368` is on ancestor SHA `2d27400`; staged-header and helper include-scope checks PASS, Build still IN_PROGRESS at last poll, TRX/artifact pending. No current-tip Build/TRX/artifact success is claimed.
- This commit contains no production C change. Local tests NOT RUN. Current-main firmware L3 and router hardware L4 NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main`, then inspect push Actions whose `head_sha` exactly equals it:
- Process inventory: confirm the corrected RStats matcher parses and the full `Verify shared-library and RC integration boundaries` step completes. Inspect any next source-contract failure from the full log rather than relaxing the assertion.
- Reconfirm WAN callback, VPN server, AI handoff, LLTD, ESRCH race and the other exact-head checks if any workflow was rerun or superseded.
- Follow XY-C1 run `52024680368` to its Build/TRX/artifact conclusion, but require a same-production-source exact-SHA Build + TRX + artifact before marking L3 verified.
- Once current red gates pass, continue with the next distinct caller-backed P1 RC/PID1 startup-result or service-lifecycle issue from `REFACTOR_ROADMAP.md`; avoid reopening already closed WAN IPv6/native-route, selector/sysctl, DHCPv6 IA and WDS/APCLI slices without new evidence.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

