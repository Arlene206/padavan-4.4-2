# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- This checkpoint starts from main SHA `06fdafea18673cacfa5238d2b22423cec509c045`; read the live ref for the current HEAD.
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

1. Exact-head `5a9ac680a34288f2655aec72c93b72ee804d404e`: DHCPv6 IA `52022778486` passed detached-daemon rollback and callback-generation GNU89 regressions but failed a checker whitespace assertion on `errno = ERANGE;`; WAN callback `52022778455` failed at the corresponding startup check. LLTD lifecycle `52022778380` passed its GNU89/ASan/UBSan lock test, then failed only because its checker expected a `status=%d` log while production emits `errno=%d`. Those two checker fixes are in 06fd.
2. Exact-head Process run on 5a, `52022778463`, passed 89 earlier steps including the optional daemon policy C binary, autostart shell regression, SCUT/MentoHUST checked-NVRAM and SCUTClient credential parser; it then failed at `check_optional_app_start_status.py:194`. That checker expected obsolete `if (saved_errno)` and direct `errno = saved_errno;` in `flash_firmware()`. Production instead normalizes/logs first-stop errno with `saved_errno ? saved_errno : EIO` and restores via `rc_service_lifecycle_restore_errno(saved_errno > 0 ? saved_errno : EIO)`. Current commit aligns those assertions.
3. Exact-head 06fd Actions include DHCPv6 IA `52022982697`, WAN callback `52022982667`, Process `52022982698`, LLTD `52022982707`, XY-C1 `52022982735`? No: XY-C1 is the earlier 5a run `52022778343`, queued/in progress; 06fd exact run list did not include XY-C1 at the latest query. Confirm current 06fd runs; no firmware build/TRX/artifact completion is yet claimed. Process/LLTD/DHCP jobs are validating 06fd checker fixes.
4. This commit changes one checker plus handoff/log only. No production C source or C regression changed; no local tests are claimed. Keep completed WAN IPv6/native-route, WAN selector, and WDS/APCLI review slices closed absent new evidence.

## Verification boundary

- Main SHA `5a9ac680a34288f2655aec72c93b72ee804d404e`: 802.1x event-loop/RADIUS `52022778350` PASS; HTTPD `52022778340` was in progress at last query; AI `52022778414` was queued; XY-C1 `52022778343` was in progress at install/build-dependency stage (Build/TRX/artifact not yet complete).
- Same SHA DHCPv6 IA `52022778486` failed at the direct-text ERANGE matcher after detached-daemon rollback and callback-generation GNU89 tests passed; WAN callback `52022778455` failed at the matching source gate; LLTD `52022778380` passed its cross-process lock regression and failed at the stale errno/status log matcher. Checker corrections are in 06fd.
- Process `52022778463` on 5a failed after 89 successful or completed steps at `check_optional_app_start_status.py:194`, which expected direct saved_errno testing/assignment. Production uses the ternary fallback and shared errno restoration helper; current commit corrects this checker. The same run's preceding SCUT, MentoHUST, credential parsing and optional-daemon regressions passed.
- Exact-head 06fd Action runs included DHCPv6 IA `52022982697`, WAN callback `52022982667`, Process `52022982698`, LLTD `52022982707` (initially queued/in progress). No local C/Python tests or firmware L3/L4 result is claimed.
- A PASS on an older SHA does not validate a newer SHA; check exact current main.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main` and inspect exact-head Actions after this checker correction:
- Process inventory/lifecycle — confirm DNS Forwarder errno-aware aggregate and firmware first-stop errno source contracts.
- DHCPv6 IA and WAN DHCP callback — confirm corrected body extractor and ERANGE token.
- LLTD daemon lifecycle — confirm errno diagnostic checker.
- XY-C1 firmware — locate the current exact-head workflow and require Build, TRX and artifact upload on one SHA.

Read failed job logs. Continue with another distinct P1 caller-backed startup/network defect while pending; don't re-audit completed WAN IPv6, WAN interface/sysctl or WDS/APCLI slices.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

