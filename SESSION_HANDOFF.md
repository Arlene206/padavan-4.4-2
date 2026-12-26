# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- This checkpoint starts from main SHA `b2069b1b23a223c9588fdabcb83cb31bf188a469`; read the live ref for the current HEAD.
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

1. Exact-head b206 Actions: AI handoff `52023181995` PASS; MiniUPnP UDP `52023181898`, NFQUEUE `52023181926`, network/lease `52023181959`, select bounds `52023181924`, SSDP M-SEARCH `52023181931`, options parser `52023181912`, and 802.1x event-loop/RADIUS `52023181889` PASS. HTTPD `52023181864` was still in progress at last poll. DHCPv6 IA `52023181930` and WAN DHCP callback `52023181870` both passed the detached-daemon rollback / callback-generation C tests and failed only in the shared source checker at line 489: declarations in `stop_body` were searched with whitespace-free tokens. Current commit switches those lookups to the existing `stop_body_compact` representation.
2. Exact-head Process inventory run `52023076642` on parent SHA `3244c49faf4a184b52da2b4449ef78b74b2bc59b` passed the C and shell regressions through DNS Forwarder, IAPP and optional-daemon recovery contracts, then failed at `check_optional_app_start_status.py:598`: the source correctly logs `cannot verify rstats readiness (errno=%d)`, while the checker expected `status=%d`. Current commit matches the emitted errno diagnostic.
3. XY-C1 run `52022778343` on production source SHA `5a9ac680a34288f2655aec72c93b72ee804d404e` was still at Build XY-C1 on the last poll, with TRX verification and artifact upload pending. This is the only currently tracked full firmware build; do not claim L3 until Build, TRX and artifact all pass on that same source SHA.
4. Current commit is two checker corrections plus refreshed handoff/log. No production C/test code changed and no local C/Python tests are claimed. After rerun, continue P1 caller-backed startup/lifecycle review; do not reopen completed WAN IPv6/native-route, WAN interface/sysctl or WDS/APCLI slices without new evidence.

## Verification boundary

- Main SHA `b2069b1b23a223c9588fdabcb83cb31bf188a469`: AI handoff `52023181995`, MiniUPnP UDP `52023181898`, NFQUEUE `52023181926`, network/lease `52023181959`, select `52023181924`, SSDP `52023181931`, options `52023181912`, and 802.1x `52023181889` PASS; HTTPD `52023181864` was in progress at last query.
- Same SHA: DHCPv6 IA `52023181930` and WAN callback `52023181870` both passed their C regressions (including detached-daemon startup rollback and DHCPv6 callback generation), then failed at the stop-diagnostic source contract because the checker used un-compacted source for compacted tokens. Corrected in this commit.
- Parent main SHA `3244c49faf4a184b52da2b4449ef78b74b2bc59b`: Process inventory `52023076642` passed multiple lifecycle C/shell and source checks, then failed at the RStats readiness diagnostic matcher (`status` vs production `errno`). Corrected in this commit.
- Parent SHA `06fdafea18673cacfa5238d2b22423cec509c045`: LLTD `52022982707` PASS, but Process run `52022982698` was cancelled before later checker coverage. Exact-head replacements are still needed for the latest checkers.
- XY-C1 firmware run `52022778343` on production source SHA `5a9ac680a34288f2655aec72c93b72ee804d404e` was at Build XY-C1; TRX and artifact upload pending. No L3/L4 claim.
- This commit is checker/handoff-only; no local C/Python execution claimed. Check exact current SHA runs after push.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main` and inspect the exact-head Actions:
- DHCPv6 IA publication and WAN DHCP callback: verify the compact-source stop diagnostic assertions now pass and all remaining tests complete.
- Process inventory/lifecycle: verify the RStats errno diagnostic assertion and the later lifecycle tests.
- HTTPD on b206 if still running.
- XY-C1 run `52022778343`: verify Build, TRX and artifact upload all finish successfully on source SHA `5a9ac680a34288f2655aec72c93b72ee804d404e`.

Read every failed job log. Continue a distinct P1 caller-backed startup/lifecycle defect while workflows are pending; keep completed WAN IPv6, WAN selector/sysctl and WDS/APCLI audits closed absent new evidence.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

