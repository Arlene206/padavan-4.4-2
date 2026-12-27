# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- Active source/test baseline at this checkpoint: parent main SHA `2623b3a26f19037a2f67fe15f2421b074af5e0a1`; this follow-up hardens all SmartDNS DNSMasq MD5 reads so command and malformed-output failures cannot be hidden by awk pipelines. Fetch live `main` and exact-head Actions on takeover.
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

1. Exact parent SHA `e255592f423dcdb8a789a276c16f9ba151fa9b4d` contains the SmartDNS br0 snapshot fail-closed fix. Process inventory `52028684323` PASS; full Process regression `52028684361` was cancelled by a later push.
2. Exact parent SHA `e255592` DNSMasq lifecycle `52028684302` FAILED only because `scripts/check_smartdns_dnsmasq_config.py` required a historical PASS marker. Follow-up `2623b3a` restored that marker and added a separate one-query message; run `52028914834` was IN_PROGRESS at last poll.
3. New defect: runtime snapshot, `Start_smartdns()`, and `Stop_smartdns()` each used `md5sum "$dnsmasq_Conf" | awk ...`, so successful awk could mask md5sum failure. The new `smartdns_read_dnsmasq_md5()` helper preserves md5sum status, validates a 32-character hexadecimal digest, and returns EIO for malformed output. Runtime snapshot aborts before lifecycle work; start uses transactional rollback; stop preserves daemon/retry state before firewall/daemon teardown.
4. Runtime snapshot regression tests helper success, original md5sum status 75, malformed-output EIO, and status 76 propagated through the full runtime loader. `check_smartdns_lifecycle.py` asserts all three call sites and stop ordering. Local tests NOT RUN.
5. Exact `2623b3a` Actions pending at last poll: DNSMasq lifecycle `52028914834`, Process inventory `52028914657`, full Process regression `52028914783`, XY-C1 `52028914746`, plus MiniUPnP, USB storage, 802.1x and AI jobs. Require exact-head results after this commit.
6. Ancestor `7db3874` Process run `52028274914` failed at an 802.1x source-contract assertion even though direct exact-blob matching found its expected 5GHz launch token in the exact source. The latest full Process job is authoritative for whether that issue reproduces.
7. XY-C1 source-equivalent Build/TRX/artifact evidence remains only on ancestor `2d27400f63b4b92569e9291b085f09e88dc4f9bf`; current tree L3 not verified. L4 hardware NOT VERIFIED.

## Verification boundary

- e255 SmartDNS br0 snapshot fix: Process inventory `52028684323` PASS; full Process regression `52028684361` cancelled by superseding push; DNSMasq lifecycle `52028684302` failed only on historical output marker, restored in `2623b3a`.
- Exact `2623b3a`: DNSMasq lifecycle `52028914834`, Process inventory `52028914657`, full Process regression `52028914783`, XY-C1 `52028914746`, and parallel regression jobs were queued/running at last poll.
- This commit adds the checked MD5 helper, all call-site error propagation and shell/source regression coverage. Local tests NOT RUN.
- Ancestor `7db3874` Process workflow failed a 5GHz 802.1x matcher present in its exact source/checker blobs; current full Process Actions must establish whether reproducible.
- L3 XY-C1 source-equivalent PASS only on ancestor `2d27400`; L4 NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Fetch live `main`, then inspect Actions attached to that exact SHA:
- Verify the MD5 helper tests: normal digest, md5sum status 75, malformed digest EIO, and status 76 propagated through runtime NVRAM snapshot.
- Verify exact-head DNSMasq lifecycle and full Process workflow, including current 802.1x source checker and all later lifecycle steps.
- Verify e255 follow-up marker restoration in the DNSMasq test checker.
- Resolve exact-head failures before selecting another caller-backed P1 defect from `REFACTOR_ROADMAP.md`; L4 remains open until physical router validation.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

