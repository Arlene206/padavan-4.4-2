# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development target: `main` only.
- Live `main` at the start of this checkpoint: `ad628c4d9643ce00ea04d1acd9128f1dad6e3515`; the atomic follow-up corrects a regression expectation exposed by its exact-head Process run. Re-fetch live main before any subsequent write.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only forever.
- Legacy PR #1 work is already on main; do not repeat that audit.
- Active P1 is shared Process PID-file identity and Multi-WAN batch generation revalidation. Production/test commit `d306103`, fake-procfs declaration fix `1fd00c5`, VPN checker scope fix `dac7f98`, Process workflow boundary/indentation fixes `6d44048` and `0b305e7`.
- Exact Process run #52053251285 on `0b305e79d73721a1d296cd0370a401c697ad7b80` FAILED only at the shared-library/RC integration checker: its compact-source assertion expected `entries==NULL`, while the actual defensive condition is `(!entries&&entry_count!=0)`. The underlying C PID-file regression step completed before this source-checker failure.
- Exact VPN run #52053008663 on `dac7f98` PASS. No local checkout/compiler is available; local test execution is NOT RUN. Firmware L3 and hardware L4 are NOT VERIFIED for this source SHA.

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

P1 — Finish shared Process PID-file batch generation revalidation.

- Final batch snapshot permits another same-name process only when a different batch PID-file entry was already validated RUNNING with exact PID/start-time identity. An untracked generation or reused target PID is UNKNOWN/EAGAIN. Single-path reads remain PID-specific.
- Exact Process fail-closed run #52053730484 on `ad628c4d9643ce00ea04d1acd9128f1dad6e3515` failed at the GNU89/ASan/UBSan PID-file regression: `test_process_pidfile_batch_recheck_allows_authorized_sibling()` expected `RUNNING`, but the set API correctly aggregates a confirmed stale member as `ABSENT`. A validated sibling only prevents an inconclusive `UNKNOWN/EAGAIN`; it does not make the stale PID-file entry RUNNING. The earlier batch regression already covers this authorized-sibling outcome. THIS atomic correction changes only the mistaken test expectation; production C is unchanged.
- The final-inventory regression still requires an untracked same-name process generation to return UNKNOWN/EAGAIN. Process inventory run #52053730458 on the same parent passed.

## Verification boundary

- On parent `ad628c4d9643ce00ea04d1acd9128f1dad6e3515`, Process inventory #52053730458 PASS. Process fail-closed #52053730484 FAILED at step 19, `Compile and run process PID-file identity record regression`, assertion in `test_process_pidfile_batch_recheck_allows_authorized_sibling()`: expected RUNNING rather than the set API's correct ABSENT aggregate. The failing binary compiled with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan; preceding lifecycle and procfs regressions passed.
- This commit corrects the test to expect ABSENT while retaining the authorized-sibling case. Exact-head Process Actions for this commit must complete before declaring the P1 slice validated. Other exact-parent push runs: LLTD, Service ESRCH, AP/router mode and HTTPD PASS; NVRAM transaction audit was PENDING at the checkpoint.
- No local C/Python tests were run (no local checkout/toolchain). Firmware MIPS/uClibc L3 and physical-router L4 remain NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main` and inspect push Actions whose `head_sha` exactly matches it, especially Process fail-closed and Process inventory. Confirm the corrected authorized-sibling regression returns ABSENT, the separate untracked-generation case remains UNKNOWN/EAGAIN, and the shared-library/RC source integration boundary passes. Inspect any failure's first causal step and log.

A PENDING exact-head run is not a stop condition: continue an independent queued P1 task and return to it later. Once Process fail-closed and inventory pass on the same current SHA, close this batch PID-file slice and rotate to the next high-risk unaudited user-space module. Preserve the rule that a single-path PPPD read is PID-specific.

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

