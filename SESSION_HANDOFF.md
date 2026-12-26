# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- Active source/test baseline at this checkpoint: main SHA `8c0f5450bb35afbd9043e55854e19d284ec00dbf`; fetch live `main` on takeover because this commit changes a CI source checker and handoff/log records only.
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

1. Current parent main SHA `8c0f5450bb35afbd9043e55854e19d284ec00dbf` fixed the malformed RStats diagnostic loop, allowing the exact-head Process inventory workflow `52026212505` to pass its Python parsing and reach the next firmware-update teardown contract.
2. Process run `52026212505` passed the preceding 127 workflow steps, including detached worker exec handshake, process inventory, PPPD/PPP PID-file identity, VPN client PID-file lifecycle, BusyBox udhcpc identity, PID1/recovery-shell setsid policy, and RC notification retry. It then failed at `scripts/check_process_lifecycle_integration.py:1512` with `ValueError: substring not found`: the checker searched `compact_flash` (which strips all whitespace, including inside C string literals) for three un-compacted firmware-update abort diagnostic markers. The current change normalizes each expected marker with the same whitespace compaction before lookup; the following rollback/errno/return ordering assertions remain intact.
3. Exact SHA `8c0f545` PASS: AI handoff `52026212508`, HTTPD `52026212519`, LLTD lifecycle `52026212495`, 802.1x `52026212571`, and MiniUPnP network/lease `52026212570`, options `52026212612`, UDP `52026212584`, NFQUEUE `52026212527`, select `52026212516`, and SSDP bounds `52026212521`.
4. The Process job reached the checker after step 91 (91 earlier steps passed; later test steps 129–152 were skipped after the assertion). This new fix must be validated by a fresh exact-head Process run; there may be additional source contracts later in the checker.
5. XY-C1 run `52024680368` is still on ancestor SHA `2d27400f63b4b92569e9291b085f09e88dc4f9bf`: DUID staging, RC static-inline helper include-scope, Build, TRX verification and artifact upload passed. Commits after that SHA through current parent `8c0f545` change only CI/checker/handoff/log files, not production firmware source. This is qualified source-equivalent L3 evidence, not a current full-tree exact-head workflow. L4 router/hardware validation remains NOT VERIFIED.
6. This commit changes one Python source checker plus handoff/log only. No production C changes. No local checkout/test execution is available; do not claim local tests.

## Verification boundary

- Exact parent SHA `8c0f5450bb35afbd9043e55854e19d284ec00dbf`: Process inventory `52026212505` FAILED at the firmware-update abort marker lookup in `check_process_lifecycle_integration.py:1512`; the preceding 127 workflow steps completed successfully. The failure is in the source checker’s whitespace normalization, not in a C regression.
- Same SHA PASS: AI handoff `52026212508`, HTTPD `52026212519`, LLTD lifecycle `52026212495`, 802.1x `52026212571`, MiniUPnP network/lease `52026212570`, options `52026212612`, UDP `52026212584`, NFQUEUE `52026212527`, select `52026212516`, SSDP bounds `52026212521`.
- Ancestor XY-C1 run `52024680368` on source-equivalent SHA `2d27400f63b4b92569e9291b085f09e88dc4f9bf`: DUID staging, RC helper include-scope, Build, TRX verification and artifact upload all PASS. No production firmware source changes occurred after that SHA through `8c0f545`; exact full-tree `8c0f545` did not run XY-C1.
- This commit changes only the Process source checker and handoff/log. Local tests NOT RUN. Source-equivalent firmware L3 evidence exists as qualified above; L4 NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main`, then inspect push Actions whose `head_sha` exactly equals it:
- Process inventory: verify the firmware-update teardown abort marker loop now matches compacted source text and its rollback/errno-preservation order checks pass. Inspect the full job log for the next failed assertion, then continue through later workflow steps 129–152.
- If Process passes, resume the next distinct caller-backed P1 startup-result propagation item from `REFACTOR_ROADMAP.md`; avoid repeating already-covered PID-file ENOENT, PID identity, service lifecycle or wireless slices without new evidence.
- XY-C1 has source-equivalent Build/TRX/artifact PASS on ancestor `2d27400`, not an exact full-tree `8c0f545` run. L4 remains open until router hardware is tested.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

