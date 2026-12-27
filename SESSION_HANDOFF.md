# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- Active source/test baseline at this checkpoint: parent main SHA `7db3874385e7a3ffbc4b4fef5bf547eb521720db`; this atomic follow-up closes a SmartDNS br0 snapshot error-propagation gap and registers its runtime regression in Process CI. Fetch live `main` and exact-head Actions on takeover.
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

1. Main source commit `e255592f423dcdb8a789a276c16f9ba151fa9b4d` implements the SmartDNS one-shot br0 interface snapshot and fail-closed error propagation.
2. Exact-head Process lifecycle regression run `52028684361` was IN_PROGRESS at step 92 (out of 153) at last poll; Process lifecycle inventory run `52028684323` PASS. Do not confuse inventory-only PASS with the full lifecycle regression.
3. Exact-head DNSMasq lifecycle run `52028684302` FAILED at step 3 because `scripts/check_smartdns_dnsmasq_config.py` requires the historical stdout marker `valid runtime snapshot captures settings and LAN cleanup context: PASS`. The expanded test had renamed that line while adding the stronger one-snapshot assertion. This follow-up restores the original marker and emits a separate message for the new one-query assertion; no test coverage is removed and no product behavior changes.
4. Exact-head e255 other PASS: MiniUPnP network/lease `52028684534`, SSDP M-SEARCH `52028684399`, file-size guard `52028684474`, 802.1x event-loop/RADIUS `52028684410`, options parser `52028684342`, HTTPD security `52028684356`, AI handoff `52028684345`, UDP framing `52028684344`, NFQUEUE SSDP `52028684371`, select bounds `52028684340`. XY-C1 `52028684433` and USB storage `52028684318` were still running at last poll. Fail-closed umbrella `52028684361` still running.
5. Exact ancestor `7db3874385e7a3ffbc4b4fef5bf547eb521720db` Process run `52028274914` FAILED step 128 in its 802.1x source-contract check. Comparing its exact checked-in Python checker and `net_wifi.c` blobs shows the asserted 5GHz launch string is present in compacted source, so the CI failure is not yet explained; rerun the current full Process workflow and investigate only if reproduced.
6. XY-C1 source-equivalent L3 Build/TRX/artifact remains PASS only on ancestor `2d27400f63b4b92569e9291b085f09e88dc4f9bf`; current SHA L3 not verified yet. L4 hardware NOT VERIFIED.

## Verification boundary

- e255 exact-head Process lifecycle inventory `52028684323` PASS; full Process lifecycle regression `52028684361` was running at step 92/153 at last poll.
- e255 DNSMasq lifecycle `52028684302` FAIL: step 3 assertion in `scripts/check_smartdns_dnsmasq_config.py:155` expected original pass marker. Test-only follow-up restores the expected line and separately reports one-query assertion.
- e255 parallel PASS: MiniUPnP network/lease `52028684534`, SSDP M-SEARCH `52028684399`, workflow file-size guard `52028684474`, 802.1x event loop `52028684410`, options `52028684342`, HTTPD `52028684356`, AI handoff `52028684345`, UDP `52028684344`, NFQUEUE/SSDP `52028684371`, select `52028684340`. XY-C1 `52028684433`, USB storage `52028684318`, and umbrella process run `52028684361` were pending at last poll.
- Exact ancestor `7db3874` Process run `52028274914` failed on a 5GHz 802.1x compact-source assertion; direct inspection confirmed the expected launch token exists in the exact source and checker blobs. Current full Process regression is the authoritative rerun.
- L3 XY-C1 evidence only source-equivalent PASS on ancestor `2d27400`; L4 NOT VERIFIED. No local tests claimed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main`, then inspect Actions for its exact SHA:
- Verify the full `process-lifecycle-regression` workflow and umbrella process run, especially step 128 and all subsequent lifecycle checks that were skipped on ancestor `7db3874`. The earlier 802.1x matcher must be reproduced or ruled out using exact-head logs.
- Verify DNSMasq lifecycle now passes with the restored historical stdout marker and the additional one-query assertion.
- Verify the SmartDNS runtime snapshot test runs inside Process CI and checks status 74 propagation / no later md5 read.
- Continue any new independent failures in exact-head Actions; don't treat pending runs as PASS.
- Then select the next caller-backed P1 issue in `REFACTOR_ROADMAP.md`; L4 remains open until physical router validation.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

