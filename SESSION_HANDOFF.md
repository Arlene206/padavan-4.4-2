# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development target: `main` only.
- Live `main` at this checkpoint: `6d44048eafa56b4508b1ce1d051945eda27363d2`; this commit repairs an indentation error in the Process workflow's inline Python and is based on that exact parent.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only forever.
- Legacy PR #1 changes are already present on main; no repeat audit needed.
- Active P1: shared Process PID-file identity and Multi-WAN batch generation revalidation. Source/test commit `d306103`; fake-procfs declaration fix `1fd00c5`; VPN checker-scope correction `dac7f98`; Process workflow-boundary update `6d44048`.
- Exact VPN server lifecycle #52053008663 on parent `dac7f98fd46e4062120a7fd168645c44d952b3f1` PASS. Process inventory #52052839209 on `1fd00c5` PASS. Process fail-closed #52052839243 on `1fd00c5` FAILED at a stale boundary lookup. Workflow update `6d44048` then failed before jobs could start because the replacement multiline Python statement was indented outside the YAML literal block. THIS COMMIT corrects the indentation.
- No local checkout/compiler is available; local tests are NOT RUN. Firmware L3 and hardware L4 are NOT VERIFIED for this SHA.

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

- Final batch snapshot confirms a stale PID-file target only if every other same-name live PID is authorized by a different batch entry already validated RUNNING with exact PID/start-time identity. The same stale target PID being live/reused remains UNKNOWN/EAGAIN.
- Single-path checks pass `NULL, 0`, retaining per-WAN PID-specific behavior; another PPPD link does not block the current one.
- GNU89 regression `test_process_pidfile_batch_recheck_rejects_untracked_generation` covers a validated sibling and an untracked same-name process appearing only in the final scan.
- Current failure is test plumbing: after correcting the relocated struct boundary, the workflow YAML was invalid because the continuation lines in the inline Python call lost their required indentation. THIS COMMIT only restores YAML/Python indentation.

## Verification boundary

- Exact Process inventory #52052839209 on `1fd00c590616509ed857fd5ca19e6083f66c5131` PASS.
- Exact Process fail-closed #52052839243 on `1fd00c5` failed at the inline source-contract boundary with `ValueError: substring not found`; its preceding GNU89 `-Werror`, ASan/UBSan PID-file test binary compiled and ran with `process PID-file record regression: PASS`.
- Workflow-file update #52053159052 on `6d44048eafa56b4508b1ce1d051945eda27363d2` failed before starting jobs because the new multiline Python statement was dedented out of the YAML `run: |` block. No test result can be inferred from that run. THIS COMMIT restores indentation and must be validated by a new exact-head Process run.
- VPN lifecycle #52053008663 on exact `dac7f98fd46e4062120a7fd168645c44d952b3f1` PASS.
- Parent `c381708` Process #52051779417 PASS (156/156), Service ESRCH #52051779407 PASS, LLTD #52051779405 PASS, HTTPD #52051779412 PASS. No local tests or firmware L3/router L4 are claimed for the current SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main`, then inspect the Process inventory/fail-closed run whose head SHA exactly matches it. Confirm the workflow YAML loads and its inline Python locates `process_pidfile_read_identity_set_internal()` as the single-path wrapper boundary. Confirm the C PID-file identity regression, especially the batch sibling allowlist/untracked-generation test, remains green under GNU89, `-Werror`, ASan and UBSan.

If it fails, inspect the first causal failure (YAML parse, source-contract, or C test) and repair that layer without weakening batch PID-file authority or per-WAN single-path semantics. VPN server lifecycle passed on parent `dac7f98`; recheck an exact-head run if triggered by the next commit. If PENDING, continue an independent P1 task and return to it after validation.

No firmware L3 or hardware L4 claim without exact-SHA build/artifact/boot evidence.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

