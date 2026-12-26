# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- Parent SHA for the current IPv6 checker and handoff correction: `963ecc74f79031019ca28cbd1d5c07ab3e5b2171`. Read the live main ref to obtain the resulting SHA.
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

1. Query the exact-head Actions for the new main SHA. Primary gates: IPv6 service-type checked-read, AI handoff documentation, XY-C1 firmware host validation, WAN DHCP callback, and DHCPv6 IA publication if triggered.
2. On parent SHA `963ecc74f79031019ca28cbd1d5c07ab3e5b2171`:
   - IPv6 service-type run `52020032321` reached all source checks then failed only at the LAN/SIT interface-presence assertion. The checker expected `errno=0;wan6_interface_presence_read(...)`, but current source correctly uses `errno=0; presence_status=wan6_interface_presence_read(...)`. This exact call form is fixed in the current commit; verify on new SHA.
   - AI handoff run `52020032405` failed solely because the handoff did not contain the exact sentence `The checkpoint is mandatory; a document edit is conditional.`. The current handoff uses that exact required sentence.
   - The preceding exact-head IPv6 service run `52019877929` on `44e6c8f...` passed compiled C regression binaries but failed source-checker assertions; the callback primary-error matcher and LAN RADV errno order were corrected in the next commits.
3. XY-C1 run `52019235660` on `d693307...` failed at an obsolete firmware stop errno assertion. Production uses `rc_service_lifecycle_restore_errno(saved_errno > 0 ? saved_errno : EIO)`; the current `check_firmware_update_notification.py` verifies both the call and the helper implementation in `service_start_status.h`. That checker change has not yet been confirmed by an exact-head XY-C1 run.
4. WAN callback and DHCPv6 IA on older SHAs exposed checker/test-only failures that were corrected by commits `d693307...`, `f95cd5a...`, and `599f328...`. Their predecessor run results must not be transferred to current main.
5. After exact-head CI triage, continue only with a concrete IPv6 startup/callback defect supported by source and a focused regression. Do not repeat the already-covered retained-lock audit.
6. Exact-head AI handoff run `52020271885` on main SHA `2a989b435fc6f33a2fe42e39a07e861de6d09de1` failed because the handoff omitted the validator's literal requirement `one atomic main commit`. This checkpoint now states that exact contract; rerun the AI handoff workflow on the next main SHA. On the same SHA, IPv6 service-type run `52020271894` passed. MiniUPnP UDP framing (`52020271927`) and HTTPD auth/security (`52020271936`) were still in progress at the last check; do not block independent work on them.

## Verification boundary

- On SHA `963ecc74...`, the IPv6 workflow failed in Python integration-checker execution after the earlier C and source-contract step had passed. The next traceback was `ValueError: substring not found` at the interface-presence call matcher; this is a checker failure, not evidence of a production C failure.
- The AI handoff job on the same SHA rejected the missing exact checkpoint sentence before any code/test result was claimed.
- On SHA `44e6c8f...`, the IPv6 C regression binaries passed before the LAN RADV source matcher failed. On earlier `d693307...`, DHCPv6 IA and WAN callback C test binaries passed until the respective stale checker assertions failed.
- On SHA `62ee71a...`, WAN 6rd and process-lifecycle workflows passed; do not infer current firmware status from those runs.
- No local Python checker or C regression was run during this session. No target MIPS/uClibc firmware build, TRX/artifact validation or physical-router test is claimed.
- On main SHA `2a989b435fc6f33a2fe42e39a07e861de6d09de1`, IPv6 service-type run `52020271894` passed; AI handoff run `52020271885` failed on the missing literal atomic-main wording now corrected above. MiniUPnP UDP framing (`52020271927`) and HTTPD auth/security (`52020271936`) were in progress at the last check.
- A PASS on an older SHA does not validate this commit. Only exact-head main push Actions can close the active gates.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch the live `main` ref and inspect exact-head push runs for the AI handoff documentation contract first, then the other required gates:
- `IPv6 service-type checked-read regression`;
- `AI handoff documentation contract`;
- `XY-C1 firmware validation`;
- `WAN DHCP callback stability`;
- `DHCPv6 IA publication/delegated-prefix stability`, if triggered.

Inspect any failed job logs rather than guessing from a summary. Fix the first real failure with its focused source regression or checker-contract correction. Do not wait for PENDING workflows; use time for an independent source-backed task. Re-fetch main before every write, create every changed blob, one full tree and one commit, then update the ref with `force=false` and the exact expected SHA.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

