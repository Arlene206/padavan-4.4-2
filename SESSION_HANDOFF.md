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

1. Exact parent SHA `6a5f58f1727e5ce7ea1d0edfc434130400a29313` Process Inventory run `52027765662` FAILED at step 128 because the Python checker had two stale UPnP diagnostic literals. The following checker-only commit `7db3874385e7a3ffbc4b4fef5bf547eb521720db` corrected both expected strings from `errnod` to `errno%d`.
2. Exact-head Process run `52028274914` on `7db3874` was IN_PROGRESS at the last poll, with job `160868322336` at step 4 (`Validate Shadowsocks fail-closed process-group status`). Its result was not yet available; it is an ancestor run, not evidence for this source update.
3. New source defect: `smartdns_load_runtime_nvram_state()` ran two separate `ifconfig br0 | grep | awk` pipelines for IPv4 and IPv6. Because POSIX pipeline status is the last `awk`, a failing `ifconfig` could be hidden and an empty address snapshot treated as successful. The function could then advance into SmartDNS start/stop/restart cleanup with no valid LAN snapshot, and the original interface-query error was lost.
4. This atomic change executes `ifconfig br0` once, returns its exact nonzero status immediately on failure, and parses both address values from that same captured output. The runtime snapshot regression now injects status 74, asserts the failure is preserved, asserts no subsequent DNSMasq digest read occurs, and verifies the successful IPv4/IPv6 values come from one interface query. The existing shell regression is now wired into the Process lifecycle job.
5. The preceding exact `6a5f58f` parallel Actions passed: UDP `52027765691`, SSDP M-SEARCH `52027765709`, options `52027765838`, select `52027765804`, HTTPD `52027765844`, service ESRCH `52027765713`, LLTD `52027765764`, NFQUEUE/SSDP `52027765779`, 802.1x `52027765806`, network/lease `52027765647`, and AI handoff `52027765686`. Parent documentation-only SHA `b57dc37` had eight triggered workflows PASS; Process was not triggered by its path filters.
6. XY-C1 source-equivalent L3 Build/TRX/artifact evidence remains PASS on ancestor `2d27400f63b4b92569e9291b085f09e88dc4f9bf`, not on current full tree. L4 hardware is NOT VERIFIED.
7. This commit changes SmartDNS shell source, its runtime snapshot regression, Process workflow registration, handoff and dev log. Local checkout/test execution is unavailable; local tests are NOT RUN. Exact-head Process Actions must run both SmartDNS shell tests, the source checker, and the later lifecycle regressions.

## Verification boundary

- Exact SHA `6a5f58f` Process Inventory `52027765662` FAILED at the UPnP source-contract check (step 128) due two stale compact diagnostic literals; the checker-only correction is commit `7db3874`.
- Exact SHA `7db3874385e7a3ffbc4b4fef5bf547eb521720db` Process Inventory run `52028274914` was IN_PROGRESS at last poll, step 4; this is not evidence for the new source commit.
- Other verified runs: exact `6a5f58f` UDP `52027765691`, SSDP M-SEARCH `52027765709`, options `52027765838`, select `52027765804`, HTTPD `52027765844`, service ESRCH `52027765713`, LLTD `52027765764`, NFQUEUE/SSDP `52027765779`, 802.1x `52027765806`, network/lease `52027765647`, AI handoff `52027765686` PASS. Exact `b57dc37` had eight triggered workflow PASS; its Process path filter did not trigger.
- SmartDNS source/test/workflow update is committed on this tip; local shell regression NOT RUN. Exact-head Process result is pending.
- XY-C1 source-equivalent Build/TRX/artifact PASS only on ancestor `2d27400`; L3 is not re-established for this source SHA. L4 NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main`, then inspect push Actions attached to that exact `head_sha`:
- Process Inventory on the current source SHA: require the newly registered `smartdns_runtime_nvram_snapshot.sh` test to pass alongside `smartdns_process_lifecycle.sh` and `check_smartdns_lifecycle.py`; then inspect every step through the end of the workflow, especially all steps that were skipped after step 128 on `6a5f58f`. Fix the first real failure without weakening any fail-closed assertion.
- Also poll ancestor Process run `52028274914` only as diagnostic history; do not treat it as exact-current-source evidence.
- After the full Process regression passes, continue a distinct caller-backed P1 RC/PID1 or service lifecycle issue from `REFACTOR_ROADMAP.md`; do not reopen already-completed contracts without new evidence.
- XY-C1 L3 evidence remains source-equivalent PASS on ancestor `2d27400`; L4 remains NOT VERIFIED pending router hardware.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

