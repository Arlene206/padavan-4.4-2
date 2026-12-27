# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development branch `main` only.
- Live `main` at this checkpoint: `dac7f98fd46e4062120a7fd168645c44d952b3f1`; this workflow/docs commit is based on that exact parent. Re-fetch the branch before any further write.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only forever.
- Legacy PR #1 work is already on main; do not repeat that audit.
- Active P1 is shared Process PID-file identity and Multi-WAN batch generation revalidation. Implementation/test commit `d306103`, fake-procfs declaration follow-up `1fd00c5`, VPN checker scope fix `dac7f98`.
- VPN server lifecycle #52053008663 on exact `dac7f98fd46e4062120a7fd168645c44d952b3f1` PASS. Process inventory #52052839209 on exact `1fd00c5` PASS. Process fail-closed #52052839243 on `1fd00c5` FAILED only in its inline source-boundary assertion: it still expected `struct process_pidfile_read_entry` after the single-path wrapper, but the production patch correctly moved that type before the recheck helper.
- THIS COMMIT changes the Process workflow boundary marker to end the single-path function at `process_pidfile_read_identity_set_internal()`, while retaining the batch policy assertions and regression-name check. Exact-head Process validation must be re-run.
- No local checkout/compiler was available. Local C/Python tests are NOT RUN. Firmware L3 and router L4 are NOT VERIFIED for this source SHA.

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

P1 — Complete shared Process PID-file batch generation revalidation.

- `process_pidfile_confirm_identity_absent()` now receives optional batch authorities. In batch mode, any different live same-name PID in the final procfs inventory must match a different entry already validated RUNNING with the exact PID/start-time generation; otherwise result is UNKNOWN/EAGAIN. The stale target PID remains UNKNOWN/EAGAIN when reused.
- The single-path API passes `NULL, 0` and preserves PID-specific behavior, so another WAN's PPPD process does not block the current link.
- Regression `test_process_pidfile_batch_recheck_rejects_untracked_generation` covers a valid sibling and an extra same-name process appearing only in the final scan.
- Source checker, VPN caller checker and Process workflow assertions are aligned with the implementation. THIS COMMIT only corrects the Process workflow's outdated function-boundary marker after moving the entry structure earlier in the C file.

## Verification boundary

- Exact Process inventory #52052839209 on `1fd00c590616509ed857fd5ca19e6083f66c5131` PASS.
- Exact Process fail-closed #52052839243 on `1fd00c5` FAILED in the final inline Python source-contract step with `ValueError: substring not found` at the former boundary lookup for `struct process_pidfile_read_entry`. The preceding GNU89 `-Werror`, ASan/UBSan PID-file test binary compiled and ran successfully, printing `process PID-file record regression: PASS`. This does not make the whole workflow pass; THIS COMMIT updates the boundary to the actual batch-reader function.
- Exact VPN server lifecycle #52053008663 on parent `dac7f98fd46e4062120a7fd168645c44d952b3f1` PASS after fixing the checker binding. The VPN checker failure on `d306103` was a NameError and is superseded by that passing exact-head run.
- Other parent validation on `c381708`: Process fail-closed #52051779417 PASS (156/156); Service ESRCH #52051779407, LLTD #52051779405 and HTTPD #52051779412 PASS.
- No local tests or firmware L3/router L4 are claimed for the current source SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main` and inspect the Process inventory/fail-closed push runs whose `head_sha` exactly matches that SHA. Confirm the inline Process source contract recognizes the relocated PID-file entry structure and the batch final recheck, and that the GNU89 `-Werror`, ASan/UBSan PID-file regression remains green, including the new untracked-generation case.

If Process fails, inspect its first failing assertion/log and align the contract with the code without weakening the batch-only authority rule or single-path PID-specific semantics. The VPN server lifecycle already passed on parent `dac7f98`; recheck exact-head after the new workflow commit if it triggers that workflow. If pending, continue a distinct P1 task and return to the run. Once all Process/VPN checks pass, rotate to another uncompleted high-risk user-space area.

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

