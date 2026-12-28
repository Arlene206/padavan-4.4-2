# Current authoritative handoff — 2026-12-28 (CA rollback idempotence + SkipDBv2 readiness)

This section supersedes the older checkpoints below. Startup recovery, protocol review, main/backup comparison, and the immutable-backup check have already been completed once in this continuation. Do not repeat that recovery audit. The live code baseline checked for this checkpoint is `b8d8b390f664199365e7f4171beba3d4642b0122`; always fetch the live `main` ref before any subsequent write.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development remains main-only.
- Immutable backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; it remains untouched and must stay read-only.
- PR #1 remains closed/unmerged. Do not create branches or PRs; do not force-push.
- This continuation's completed code changes are `e7282cdc8679fca22cd49e8dc450f45732dda18f` (CA rollback source) and `b8d8b390f664199365e7f4171beba3d4642b0122` (SkipDBv2 existing-process readiness). `dc8900f2c91a747a2631a91327deee6dc3e7fc13` is a CA regression-fixture correction; `16e8aa3c205aeb20a0c273324e9e1358b6b0f527` and `b93ad97f2871cfe9e776ccfcbab67dba072625a4` align WAN source-check contracts.
- No local full firmware checkout/build or physical router was available. Build and test statements below come from exact-SHA GitHub Actions only.

## Work completed in this continuation

- CA trust-store rollback retry idempotence: `e7282cdc8679fca22cd49e8dc450f45732dda18f` replaces rollback-time per-entry "restored" markers with a pre-publication manifest of original certificate/hash leaves. If a retry occurs after an original backup has already been moved back, the manifest lets rollback preserve that restored leaf instead of deleting it as newly published data. It still removes genuinely new leaves and reports missing original leaves.
- CA regression fixture follow-up: the first exact e728 AliDDNS run #52375538493 exposed a fixture error, not a product-code failure: the second rollback attempt did not recreate the pre-existing `a-old-hash` link consumed by the first successful restore. `dc8900f2c91a747a2631a91327deee6dc3e7fc13` corrected the fixture and asserted the original manifest plus restored hash link. Exact dc890 AliDDNS #52375967329, HTTPD #52375967317, and Process lifecycle inventory #52375967408 passed.
- CA production firmware boundary: XY-C1 Firmware Validation #52375538341 passed on exact production source SHA e728, including Build XY-C1, TRX verification and artifact upload. Artifact #18083602770, 13,059,060 bytes. This verifies L3 for the CA production change at e728; the later dc890 change is test-fixture-only.
- SkipDBv2 existing-daemon readiness: `b8d8b390f664199365e7f4171beba3d4642b0122` fixes `start_skipdbv2()` returning success immediately when a process-name scan reports RUNNING. A pre-existing process now receives the same bounded readiness recheck as a newly launched process, but only a daemon confirmed ABSENT before this invocation can be rolled back. UNKNOWN preflight remains fail-closed. Policy regression distinguishes probe-required from rollback-allowed states.
- Exact b8d8 host checks: SkipDBv2 Regression #52379026289 PASS; Process lifecycle inventory #52379026301 PASS; AliDDNS #52379026159 PASS; HTTPD #52379026106 PASS; DHCPv6 IA #52379027224 PASS; WAN route operation status #52379027083 PASS; plus the exact-head AI handoff docs, wireless 802.1X rollback and the other completed host suites visible on the b8d8 push. No completed run in the current b8d8 run set reported a failure at this checkpoint.

## Active task

The b8d8 exact-source validation is still running for firmware and two-board/network-dependent suites. Continue independent source work rather than waiting. Do not claim current-main firmware L3 until the exact b8d8 XY-C1 Build, TRX verification and artifact upload all pass.

## Verification boundary

- Code baseline checked: `b8d8b390f664199365e7f4171beba3d4642b0122`.
- SkipDBv2 Regression #52379026289: PASS; focused configure/build, regression suite, daemon-readiness regression and source-order contract all passed.
- Process lifecycle inventory #52379026301: PASS.
- XY-C1 Firmware Validation #52379026068: IN_PROGRESS at the `Build XY-C1` step; all preceding integration/source/policy checks passed. TRX verification and artifact upload remain PENDING.
- Both-board Wireless DBDC cross-build #52379026608: IN_PROGRESS at firmware cross-build on both JCG-Q10Pro (MT7915 DBDC) and JCG-836PRO (MT7615 DBDC); binary/TRX checks and artifact uploads are PENDING.
- USB storage hotplug stability #52379026869: IN_PROGRESS; the numerous earlier compile/runtime and source checks passed; final storage eject/persistence check remains running.
- CA production source e728 has separate exact XY-C1 L3 PASS as recorded above. Do not transfer that L3 claim to b8d8.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Check the exact b8d8 runs #52379026068 (XY-C1), #52379026608 (both DBDC boards) and #52379026869 (USB hotplug). If any fails, inspect its exact job log and fix the source/checker cause; if they pass, record only the scope proven by those exact SHA results. Do not wait on them before independent work.
2. Continue with a caller-backed lifecycle review of `start_vlmcsd_with_mode()` / `start_iperf3_with_mode()` in `trunk/user/rc/src/services.c` and their shell entry points. Verify every startup/restart/firmware-restore caller and whether PID 1 serialization is the complete lock boundary. The wrappers/scripts appear not to share an explicit lifecycle lock; do not change code until all supported call paths prove a real concurrent start/stop race. Add a regression if the race is confirmed.
3. Do not reopen the completed wireless bridge errno, OpenVPN TAP ownership, or CA rollback work absent a new exact-head failure. For every new logical fix, use source → regression test → one complete Git tree and atomic commit → non-forced `main` compare-and-swap with `expected_sha` → exact-SHA Actions. PENDING does not block independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, confirm the active task, exact-head Actions, verification boundary and exact first action. If these facts remain accurate, leave this handoff untouched; do not create a no-op commit or commit merely to synchronize a documented SHA with live main.

# Cross-session execution mandate

This repository is one continuous engineering effort across GPT conversations. Recover once, then execute. An audit is a means, not the default endpoint. Spend the session on source changes, regression tests and exact verification rather than repeating completed recovery or writing summaries as a substitute for implementation.

- One logical slice, one atomic main commit. When several files belong to one change, create all blobs, one complete tree and one commit; update main only through a non-forced compare-and-swap using the expected prior SHA.
- Keep moving when unrelated workflows are PENDING. If an exact-SHA workflow FAILs, inspect the job log, find the cause, repair and retest before treating that slice as closed.
- Before context exhaustion, finish the current safe slice, checkpoint the exact commit/test/CI state and leave the next GPT a precise first action. Do not ask the user what to do next.
- The execution loop is modify source → test → atomic commit → inspect Actions for that exact SHA; PASS continues, FAIL is investigated, PENDING permits independent work.

---

# Historical checkpoint — 2026-12-28 (WAN monitor readiness checkpoint)

Startup recovery, protocol review, and the initial main/backup comparison were completed once in this work period. Do not repeat that audit. Continue from the live `main` ref and use the exact commit/run identifiers below.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development is main-only.
- Source/workflow commit immediately before this documentation checkpoint: `fae77d6e22cd13ddfb9bedd9519faadd2fcea997`. This docs commit advances main; inspect the live ref before the next write.
- Immutable backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. It remains read-only.
- PR #1 remains closed/unmerged. No branch, PR, force push, or direct non-CAS ref update is part of the development workflow.
- Current source change is limited to `trunk/user/rc/src/net_wan.c` plus its regression workflow. No local firmware build or router access was available.

## Work completed in this continuation

- Fixed a real `detect_wan` startup race in `net_wan.c`. `start_detect_wan_if_absent()` previously mapped generic process-inventory RUNNING to unconditional success, even though the daemon may still be between daemonization and publication of its validated `/var/run/detect_wan.pid` identity. The shared helper `detect_wan_wait_for_ready()` now confirms PID-file/process identity for both a new launch and an already-visible monitor; transient `EAGAIN` is retried within the existing bounded postcondition window, and other UNKNOWN states fail closed.
- Preserved launcher failures: a failed `eval("detect_wan")` is returned as a failure and cannot be masked by a racing PID-file belonging to another monitor.
- Added GNU89 `-Werror`, ASan/UBSan execution of the shared detached-daemon readiness regression to `.github/workflows/detect-wan-arp-stability.yml`, plus inline source-contract assertions for the existing-monitor readiness branch and launch-failure ordering. Added the shared policy/test to both push and pull-request path filters and the checker path manifest.
- Atomic source/workflow commit: `fae77d6e22cd13ddfb9bedd9519faadd2fcea997` (parent `b33ea7b95d89670bf68fe9ab21bc8d55abfd72ba`).

## Active task

Validate the WAN readiness fix on its exact SHA. The change has been committed, the workflow trigger/contract preflight passed, and the workflow-size guard passed. Do not regard the WAN regression or firmware build as passed until their exact-head Actions report success.

## Verification boundary

- Exact source SHA: `fae77d6e22cd13ddfb9bedd9519faadd2fcea997`.
- `WAN gateway ARP probe socket stability regression` run #52367750946: IN_PROGRESS at checkpoint. Its job includes the new “Compile and run GNU89 detached-daemon readiness regression” step, followed by the WAN source-contract check.
- `GitHub Actions Workflow File Size Guard` run #52367750931: PASS on the exact SHA above.
- `Process lifecycle inventory` run #52367751636 and `Process inventory and lifecycle fail-closed regression` run #52367750531: QUEUED on the exact SHA above.
- `XY-C1 Firmware Validation` run #52367751783: IN_PROGRESS on the exact SHA above. This is the production-source rebuild needed to refresh the prior L3 evidence after the `net_wan.c` change; L3 remains NOT VERIFIED until build, TRX verification, and artifact upload all pass.
- `AI handoff documentation contract` run #52367751755: QUEUED on source SHA `fae77d6e22cd13ddfb9bedd9519faadd2fcea997`; the present documentation commit will trigger a new exact-head check.
- Host-side preflight verified unique replacement anchors and exactly one push/PR/checker-manifest entry for each new workflow path. No local compiler/test execution is claimed; the hosted Actions run is the authoritative runtime test.
- Historical focused CI evidence remains as previously recorded below. In particular, OpenVPN server #52359177409, DNSMasq #52359951601, HTTPD #52359744691, watchdog #52360912131, and Process/LLTD/service ESRCH/HTTPD checks on their respective exact SHAs were PASS. These are not blanket claims about current-head Actions.
- No physical router validation was performed. L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Poll WAN run #52367750946 on `fae77d6e22cd13ddfb9bedd9519faadd2fcea997`. If it fails, inspect the failed job step/log, fix the cause with a minimal source/test change, then check the new exact SHA.
2. Poll XY-C1 #52367751783 and the process runs #52367751636 and #52367750531. Mark L3 only after the exact-source build, TRX verification, and artifact upload all pass.
3. Poll the AI handoff contract generated by this docs commit. The prior historical failure was due to a missing `## Current repository state` heading; this record supplies the required section.
4. Continue a separate, caller-backed P1 defect while unrelated checks are PENDING. Do not repeat startup restoration or re-audit already-closed areas without new failing evidence.

## Mandatory handoff checkpoint

Before ending the next session, record the live main SHA, the exact source/test commit, each relevant exact-SHA Actions result, and the next concrete source task. Keep the backup branch untouched. Each logical change must be one complete Git tree/commit and main must advance only with `force:false` and `expected_sha`. A PENDING run is not a reason to stop independent work.

---

# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main and backup, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, conclude the checkpoint with no file change and no no-op commit.

## Historical checkpoint (superseded by the current header)

- Repository: Arlene206/padavan-4.4-2.
- Main immediately before this documentation handoff: `5a29eb6cc07d4f5312bbaf2d5b765d5b38bcdaf7`; this update is documentation-only.
- Latest integrated product-source SHA: `5a29eb6cc07d4f5312bbaf2d5b765d5b38bcdaf7`. It includes LAN IPv6 stored-address validation/accessor hardening (`cf1417e`, `5024099`, `6cafcf4`) and productid fallback hostname validation (`5a29eb6`).
- Earlier firmware L3 is VERIFIED on product-source SHA `c68cbc`, but that evidence predates later C-source changes. Current exact-head L3 for `5a29eb6` is PENDING: XY-C1 #52263071563 and Wireless DBDC #52263071537 were still building at checkpoint.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only. PR #1 remains closed/unmerged. No development branch is used.
- No full local firmware checkout/build is claimed. Physical-router L4 remains NOT VERIFIED.
## Latest completed work — 2026-12-28 continuation

- LAN IPv6 host snapshot: `4b09348a686920b994fe608f4884f998f57cdb22` makes the host address and IPv6 selector an atomic publication result. Read/length errors leave an empty address and disabled selector; added C regressions and source checks.
- DHCPv6 callback lock ordering: `33882115a3ab6102dcab9e1e6aa7a92b8306fb33` defers resolver/DNSMasq reconciliation until after releasing the DHCPv6 callback-session fence. The restart path owns the DNSMasq lifecycle lock before stopping dhcp6c; callback-side DNS refresh while holding the callback fence created the opposite lock order. Added an unlock gate and regression coverage.
- IPv6 restart fail-closed: `c68cbcbe86b5fbda8f69ac757e9dd7732fbd43b2` stops dhcp6c before any LLTD/HTTPD/UPnP/DNSMasq or global IPv6 teardown. If stop or callback-generation fencing fails, it releases the DNSMasq lock, preserves the primary errno and returns without changing dependent services/configuration. Added GNU89 policy tests and source-order assertions.
- Validation repair commits: `5138237b82e956d49f9d3fb95b636be5ea81f3eb` and `9ae518da6e3719a76108febdae0bee3ba78e1a05` align DHCPv6 DNS callback ordering checks; `0191e4fb9a0925d09da909cb924152529bb481f5` aligns stop-failure lifecycle checkers and the WAN-route workflow's expected regression output. The earlier `47e65fc71fac3118ee539f6130638ff4ada88971` repaired the LAN DHCP checker/workflow contract after the source snapshot change.
- Exact Actions on validation SHA `0191e4f`: WAN route #52258942234 PASS; DHCPv6 IA/delegated-prefix #52258942257 PASS; AI handoff #52258942155 PASS; HTTPD #52258942159 PASS; IPv6 service-type #52258942147 PASS; WAN DHCP callback #52258942157 PASS. Workflow-size guard #52258942179 was IN_PROGRESS at checkpoint. XY-C1 #52258942181 completed successfully as host-only validation; its Build XY-C1, TRX and artifact steps were SKIPPED because this SHA contains only checker/workflow edits, so this is not firmware evidence.
- Exact Actions on product-source SHA `c68cbc`: process-lifecycle inventory #52258606451 PASS; process fail-closed #52258606415 PASS; HTTPD #52258606340 PASS; NVRAM transaction #52258606390 PASS; DNSMasq lifecycle #52258606385 PASS; AP/router mode #52258606368 PASS; Firewall Startup #52258606350 PASS; workflow-size #52258606418 PASS; AI handoff #52258606366 PASS. Earlier IPv6 #52258606417, WAN route #52258606460 and WAN callback #52258606533 failed on stale checker expectations; the corresponding exact-SHA validation suite on `0191e4f` now passes.
- Firmware L3 on product-source SHA `c68cbcbe86b5fbda8f69ac757e9dd7732fbd43b2` is now VERIFIED: XY-C1 #52258606274 PASS (Build, TRX verification, upload); Wireless DBDC #52258606419 PASS (JCG-836PRO/BOARD_MT7615_DBDC and JCG-Q10Pro/BOARD_MT7915_DBDC builds and both uploads). Exact uploaded artifacts: `XY-C1-firmware-c68cbcbe86b5fbda8f69ac757e9dd7732fbd43b2` (13,054,486 bytes), `JCG-836PRO-mipsel-linux-musl-c68cbcbe86b5fbda8f69ac757e9dd7732fbd43b2` (21,643,485 bytes), and `JCG-Q10Pro-mipsel-linux-musl-c68cbcbe86b5fbda8f69ac757e9dd7732fbd43b2` (18,514,492 bytes). All three were unexpired at verification and expire 2027-01-04. Physical-router L4 remains NOT VERIFIED.

## Completed work and exact-SHA evidence

- WAN/VIPTV teardown callback deadlock: product fix `b61333d400b6e0786724b22a8d37827ebbcc99eb`; follow-up cleanup `ae1b2aa55ef08a3849f7d37b963173a0a439cbbd` removes obsolete locals. Root cause: `stop_wan()` held the IPTV proxy lifecycle lock while waiting/reaping udhcpc after SIGUSR2, but BOUND/DECONFIG callbacks synchronously acquire that same lock to start/stop igmpproxy. The lock is now acquired inside `stop_wan_locked()` only after DHCP callback processes have exited and is released on both complete and abort paths. The VPN lifecycle lock still encloses the WAN stop. Added standalone and workflow-inline contracts for signal → grace → reap → IPTV lock → proxy stop → interface shutdown → unlock, plus both IPTV DHCP callback lock paths.
- Checker follow-ups: `88dbacbdd3af50afa228bbc3b6e6b39de5eac6a1` makes the standalone checker select the actual `wan_down_internal()` definition rather than its forward declaration; WAN teardown #52245692890, Firewall Startup #52245692863 and Process lifecycle #52245692891 PASS on this exact checker successor. `9071b681df29e73e6ad04414138cee67939e03d8` updates the HTTPD lifecycle contract; `66b9a775bd6d937a2beef398c49634a14c512084` fixes its whitespace-normalized token expectations. Exact HTTPD #52246313481, workflow-size #52246313634 and AI handoff #52246313570 PASS on current main.
- Other exact evidence: Process lifecycle #52243164049 PASS (156/156) on checker successor `5c849fb`; WAN DHCP callback #52242316693 and HTTPD #52242316811 PASS for IPTV lease-default fix `64927b9`.
- Firmware: DBDC #52245307125 PASS on product-source SHA `ae1b2aa55ef08a3849f7d37b963173a0a439cbbd` for JCG-836PRO/MT7615_DBDC and JCG-Q10Pro/MT7915_DBDC, including firmware build, TRX verification and artifact upload for both boards. XY-C1 #52245307153 on the same source SHA remains IN_PROGRESS at the Build XY-C1 step; TRX verification and artifact upload are still pending. Do not claim full L3 until all three XY-C1 steps pass.
- Caller-backed follow-up review of `launch_viptv_wan()`, `stop_udhcpc_pidfile()`, dynamic-start rollback and BOUND/DECONFIG callbacks found no additional reproducible lifecycle-lock inversion after this fix; no speculative source change was made.

- PID-file signal authority race: source commit `a10247ccda3b3609d9298b40fb884462d41336b1`; exact Process inventory/lifecycle fail-closed regression #52243164049 PASS (156/156 steps) on checker-only successor `5c849fb65f0430bf05b6456cf4c2ff0d8094337f`. HTTPD #52243164036, workflow-size #52243163992 and AI handoff docs #52243164205 also PASS on `5c849fb`. The corresponding XY-C1 #52243080870 and DBDC #52243080935 firmware runs are still IN_PROGRESS on product SHA `a10247c`; no L3 claim yet.
- IPTV DHCP lease default: product commit `64927b9fc87fec05413f5e66436344923df945d7`; after correcting the compact-source assertion in `2c47e82e7bbfd5f2d065939a0188bae863dcbfe4`, WAN DHCP callback #52242316693 and HTTPD security #52242316811 PASS. No local compiler or L4 hardware result is claimed.

- Dogcom CLI path hardening: `457dbc9efb1af94c7b67bf065f9dd2b7950c4e9e`; CLI host regression #52171229394 PASS.
- Dogcom DHCP/PPPoE parser guards plus fail-fast workflow: `1bef6e18e09bf041b94fd1322d5fb50d99827469`; exact Dogcom #52172811333 PASS (patch application, build/warning gate, CLI invalid-path cases, both parser modes).
- LAN DNS NULL normalization before legacy `foreach`: `4d33c54345cb68525323cc31bda157e9da22d77a`; WAN DHCP callback #52173463939 PASS; XY-C1 #52173463850 PASS and DBDC #52173464020 PASS for both JCG boards through firmware Build, TRX verification and artifact upload on that exact SHA. No physical L4.
- Aria2 extraction fail-fast: `95443ee499c9e240836310b118038915778d8034`; exact #52174695013 completed Make regression, upstream configure/compile, path-confinement runtime and shipped MIPS/uClibc helper link-check.
- Aria2 interrupted-extraction recovery: `43ddf51bbafd8f3273bf95698f28e455a4b3940c`; exact #52175051263 completed the make regression, configure/compile, safe nested outputs/traversal rejection and MIPS/uClibc helper link-check.
- Aria2 dependency-graph regression/docs follow-up: `21bc0e6063ec499f9372cb0418e28158188001d5`; exact Aria2 Action #52176174030 COMPLETED SUCCESS through parallel-make regression, upstream configure/compile, safe nested outputs/traversal rejection, and shipped MIPS/uClibc helper link-check. XY-C1 #52176173949 was host-only and correctly skipped production Build/TRX/artifacts because that commit changed only Aria2 tests/docs.
- Shadowsocks TPROXY cleanup hardening: `cce4a69e18c9daabec788fa8a1c92fe81d5a93e2`. Exact fixture corrections landed in `57a2444219b306107c043f5c52efb6893051622b` (line continuations) and `cfb474cbe136abc24d0e3476e8e7f1f0c67e34c4` (quoted-heredoc mock loggers). Exact Shadowsocks Action #52176334986 on cfb completed SUCCESS: shell syntax, full startup status regression including injected TPROXY policy-rule/route/ipset delete failures and successful cleanup, DNSMasq directive cleanup, bounded process lifecycle, lifecycle lock/action serialization, adblock publication, and shutdown ordering/ROMFS integration all PASS.
- AI handoff contract #52176334993 on cfb completed SUCCESS. Process inventory #52176334970 on cfb completed SUCCESS.
- RWFS UBI sysfs-class fail-closed fix: `7e2fc935d36d54ad5a5edab8dc57a6fdee405d50`; exact USB storage #52183576294, Process lifecycle #52183576324 and related host regressions PASS. Exact XY-C1 #52183576254 and DBDC #52183576226 remained IN_PROGRESS at last poll; NVRAM audit #52183576271 was CANCELLED.
- RWFS MTD lookup errno preservation: source + GNU89 regression in `995cd354c1822c48a608f942d835c27dab99bdaa`; checker call-layout correction `c9483c2c69a55a09b3690dc322bec5c370545323`, and stale expected-ENODEV contract correction `5be5e13394d37f80430317ceddd6163413fb868b`. On exact 5be, Process lifecycle #52184454645 and XY-C1 #52184454640 were IN_PROGRESS at last poll; HTTPD #52184454642 PASS.
- detect_link SIGUSR1/SIGHUP PID-file readiness retry landed in concurrent main commit `6a8e2dc9a9c68f815e30a9f068680f63742d7116`; compile fix `2409575b9e346b7caf696381576bf8b5a6fbb3ee`, source-contract correction `84ca51b306fd0f946bc25193bc4d371527d76e49`, and PASS-output contract correction `2c19a48594b174989cf9e5bf02dbf822c28e88ef`. Exact detect_link #52184556077 PASS on current main, along with AI handoff docs #52184556058 and workflow-size guard #52184556067.
- Process lifecycle contract correction `d564c6583c5dae338eced795ac5d431aaaa3b58b`: replaced stale direct-call assertions with the actual callback/readiness-wrapper path; old exact-5be Process lifecycle #52184454645 failed only at the stale `SIGUSR1` source assertion (line 1411). On exact d564, Process lifecycle #52184874391 passed all 156 steps; ESRCH race #52184874399, HTTPD security #52184874467 and LLTD lifecycle #52184874544 also PASS.
- LAN bridge callback error-provenance fix: source, GNU89 regression, integration checker and dedicated workflow coverage landed in `086582d3de6229eb5251edaf4b61a083cc84e1ee`; the first exact LAN run #52186187372 failed in the new test because Linux `EPERM == 1`, so `-EPERM` is indistinguishable from the conventional `-1`/`errno` sentinel. Checker whitespace was corrected in `a50012df46417dba4809df45f5db5e349e04ee76`; the test now uses unambiguous `-EINVAL` and documents the ABI boundary in `be3a71a1a8c3fb1a02737fbec9330eb22d987fa9`. Exact LAN bridge run #52186326554 on be3a PASS.
- LAN bridge multicast selector validation: `71c7b667673eed2d2786a43a080835cc83547c10` validates the persisted WebUI domain (`ether_igmp` 0/1; `ether_m2u` 0/1/2) after the complete NVRAM snapshot and before any bridge/switch callback. Out-of-domain values return EINVAL without changing output selectors or applying hardware settings. Exact LAN bridge run #52186625941 PASS, including GNU89/Werror + ASan/UBSan bridge-config regression and integrated source-contract check.
- Radio schedule snapshot validation: `5873e738562e52d1359c7635832cd134682f9b6d` validates date/weekday/weekend fields in the same NVRAM transaction and clears the scheduled ON output on any failed snapshot. Wireless radio state #52187368985 PASS (GNU89/Werror + ASan/UBSan, source contract); workflow contract was aligned in `bbd49bc5196344afeb2be08da6fc81290f1672e5`, watchdog signal lifecycle #52187557351 PASS.
- Watchdog invalid-schedule fail-closed transition: `e07f07487af9e6108d17a162f664ce052a233dd4` distinguishes persisted-config errors from transient NVRAM failures, queues radio/guest OFF and retries until accepted; guest cache is invalidated only after radio OFF is accepted. Exact watchdog #52188162260 PASS, including GNU89/Werror/ASan/UBSan policy tests and source contract; AI docs #52188161906, process inventory #52188161854, process lifecycle #52188162304, AP/router #52188162151, HTTPD security #52188162127, DNSMasq #52188162384, timezone #52188162180 and workflow-size #52188162211 PASS. NVRAM audit #52188162103 was CANCELLED; XY-C1 #52188162267 and DBDC #52188162306 were still IN_PROGRESS at last poll.
- Oversized schedule-value follow-up: 82dcc03a79a292c81a1bb5b7178edef9b32a3a20 also treats ENAMETOOLONG from bounded NVRAM string reads as invalid persisted configuration (otherwise the watchdog would preserve ON for an overlong schedule). Exact watchdog #52188363981 PASS (GNU89/Werror + ASan/UBSan; watchdog_wireless_state_policy test and scheduler source contract both PASS); AI docs #52188363902, process inventory #52188363851, AP/router #52188363858, HTTPD security #52188364094 and workflow-size #52188363863 PASS. XY-C1 #52188363998 PASS (Build, TRX verification and artifact upload); DBDC #52188363944 PASS (both JCG DBDC production cross-builds, TRX verification and artifact upload); NVRAM audit #52188363993 PASS. Firmware L3 is verified on this exact SHA; physical L4 remains unverified.

- Concurrent WAN route idempotence fix: 485424e1aafe7bd30df7f6f7c56ca7e9d6ef4dd9 normalizes EEXIST to success only for MAN/WAN/IPTV gateway host/default/DNS route adds. Other errors remain visible. It adds a GNU89 regression and extends check_wan_manual_gateway.py; exact WAN route workflow #52190510939 PASS. XY-C1 #52190511220 and DBDC #52190510904 were still running at last poll; NVRAM and process inventory jobs were cancelled, so no firmware L3 is inferred for this SHA.
- MiniUPnP runtime-mode revocation fix: bc432e5f74ebdae1c7947f570d9cfe91260be0db closes an authorization gap where RCN_RESTART_NETFILTER/IPTV runtime mode-read failures skipped the firewall restart wrapper and left an already-running UPnP daemon alive; the boot-only allow flag could also permit a later restart after switching to AP mode or losing the live mode read. services_refresh_protected_listeners_runtime_policy() now lifecycle-lock-stops UPnP whenever live router mode is denied/unknown, and services_upnp_start_authorization_status() re-reads and requires verified router mode before every start/update. Added a GNU89 policy regression and source-contract checks. Exact Firewall Startup #52190652864 PASS; 41/44 exact-head push Actions PASS, 3 still IN_PROGRESS (XY-C1 #52190652873, DBDC #52190652877, USB storage #52190652824), none failed/cancelled at checkpoint. Firmware L3 is pending for bc432; physical L4 unverified.


- Static MAN IPv4 MTU activation gate: `ae0aed9a38deb01076ee54cea60024a5ebd41cfe` prevents static MAN address/default routes from publishing when a configured custom MTU fails; exact WAN DHCP callback #52191269587, WAN IPv4 connectivity #52191269229 and WAN sysfs #52191269114 PASS.
- MAN preflight marker/error preservation: `227db51244426b66dc3c001dcac1d495b3fcfee4` republishes `wanx_err=1` after checked MTU-read or IPv4-snapshot failure, preserving original and marker-write errors. The checker return contract was updated in `40bb4a9d3580769e5cf581578924de8c2b99f3ca`.
- WAN conditional-compilation parser: `4afe26c7eb5179ebfc1e0f74c78df4b6abf8ff5b` uses the preprocessor-tolerant function-body extractor for `launch_wanx()`; exact WAN #52192011069 and HTTPD #52192011084 PASS.
- Static MAN native IPv6 MTU gate: `f15ffaa2802f4511316f57acb3bcc44a7d2980b0` blocks physical native IPv6 after failed custom MAN MTU while preserving disabled-mode cleanup and PPP path. The obsolete duplicate test-name assertion was removed in `1649c1466eb0c3a9427d528fc0912b347577fa44`; exact WAN #52193285602 PASS.
- BusyBox PID 1 waitpid fail-closed fix: `2731ea1ac8ecd9668c725dee03f84714e8431e9c` distinguishes successful wait/no-child/EINTR/ECHILD from unexpected waitpid failures and halts PID 1 when ownership is uncertain. Added GNU89 regression coverage; exact PID1 reap #52192803183 PASS, Process inventory #52192803245 PASS, USB storage #52192803173 PASS, NVRAM audit #52192803199 PASS.
- Static IPoE native IPv6 MTU gate: `c853434e9ed7621c2745702454be809620b9fb15` records physical custom-MTU result and gates physical native IPv6; PPP IPv6 remains independent and disabled-mode cleanup remains reachable. Added `wan_static_ipv6_setup_allowed()` and the failure/PPP/success regression.
- IPv6 checker follow-ups: `655da5367bd85f285d42984b92cb689af51f80ce` added the separate disabled/native branch-order checks; `5f77627c08ad20e173883793455cbfe3e3305ef2` compacted the extracted function body; `cecbe1d7ba83b841702e3352022202dda8d557d3` fixed the compacted error-branch token; `292d7eb2cf99b72f140128d396f9316abe10f16d` corrected the selector tokens; `f5fb9adb4eebfa7dd2aa558fa95d0cbee7a9951e` corrected `ipv6_issit` to the actual `ipv6_is_sit` identifier in both selector tokens.
- WAN route-add idempotence: `485424e1aafe7bd30df7f6f7c56ca7e9d6ef4dd9` treats only EEXIST as success at seven MAN/WAN/IPTV gateway route-add call sites; genuine errors remain visible. Exact WAN #52190510939 PASS.
- MiniUPnP runtime-mode revocation: `bc432e5f74ebdae1c7947f570d9cfe91260be0db` lifecycle-lock-stops UPnP when live router mode is AP/unknown and revalidates mode before every start/update. Exact Firewall Startup #52190652864 PASS.


- PID 1 SIGUSR1 release failure now gates router startup: source commit `87185e4ad369458a10cc7e5ffe471f100caf28e8` moves checked unblock before `init_router()`; exact-head validation is complete after the checker repair below.
- PID 1 source-contract checker repair: `dbe081e5c0bd05b2b01ad7b210b6b3f37f1dbe1d` fixes a whitespace-normalization false failure in `check_pid1_signal_contract.py`. The replacement extracts `pid1_signal_usr1_unblock_status()` and asserts handler/block error precedence plus unblock-status return. No product C source changed in this checker-only commit. Exact PID 1 run #52195006073 PASS (all six steps, including GNU89/Werror/ASan/UBSan policy regressions and source-order checks); exact HTTPD run #52195005986 PASS.



- RWFS UBI mtd_num scan errno fix: source/test/checker commit `d18377921801a87e898420b173c73b11ebc3cd57`; exact USB storage #52237010350 and process lifecycle #52237010277 PASS, process inventory #52237010272 PASS. Firmware XY-C1 #52237010339 and DBDC #52237010286 were still IN_PROGRESS at last poll.
- WAN DNS teardown policy identity refinement: `04821c3fa606e3269163e2781f404bd13ad4a864` was an intermediate wired-only interpretation and is superseded. Corrected policy + regressions + workflow source contract are in `114f584e9382928bc0a1b0b31ebd0dc1f420a4a2`. Exact WAN teardown #52237953472 and WAN route status #52237953462 PASS; exact process inventory #52237953484, NVRAM audit #52237953539, AP/router #52237953654, HTTPD #52237953483, 802.1x #52237953603, AI docs #52237953532, workflow-size #52237953589 and MiniUPnP runs #52237953470/#52237953492/#52237953518/#52237953521/#52237953534/#52237953549 PASS. XY-C1 #52237953526 and DBDC #52237953490 remain IN_PROGRESS.

## Active task

- LAN IPv6 host address publication now validates the literal and optional CIDR suffix before NVRAM writes, host snapshot publication, legacy host extraction, or SLAAC-prefix parsing. Commits: `cf1417e0c5b639ef5d96dc73a086eec20552ad59`, `83c1e093187fb7ba00e6888e1ce40d9b41edab50`, `502409914cbd16757329f7366d1922d200469d45`, `51a95d4b0777b6b0abf4bd77ca60d3decf050808`, `6cafcf4c8d6add1685008835f58b16d47a03e47a`. The first compile exposed a missing `<arpa/inet.h>` include; it was fixed. Exact IPv6 workflow #52262236286 on `51a95d4` and #52262546644 on `6cafcf4` PASS.
- Product hostname fallback defect: `get_our_hostname()` validated `computer_name` but not independently sourced `productid` before `sanity_hostname()` and `/etc/hosts` consumers. Commit `5a29eb6cc07d4f5312bbaf2d5b765d5b38bcdaf7` validates after checked NVRAM read and returns `EINVAL` for empty/malformed fallback. `scripts/check_lan_dhcp_deconfig.py` asserts checked-read/error handling, validation, rejection and publication order.
- Exact Actions on `5a29eb6`: WAN DHCP callback #52263071582 PASS (including LAN DHCP deconfig and kernel hostname regression); DNSMasq #52263071547 PASS; WAN route #52263071527 PASS; daemon EINTR #52263071528 PASS; WAN teardown #52263071580 PASS; XUPnPD #52263071481 PASS; MiniUPnP #52263071622 PASS; HTTPD #52263071714 PASS; Firewall Startup #52263071634 PASS; AP/router #52263071642 PASS; process lifecycle #52263071584 PASS; inventory #52263071703 PASS; NVRAM transaction audit #52263071518 PASS. USB storage #52263071591, XY-C1 #52263071563 and DBDC #52263071537 were IN_PROGRESS at checkpoint.
- Current L3 on `5a29eb6` is PENDING until exact-head XY-C1 build/TRX/artifact and both DBDC board build/TRX/artifact steps complete. Earlier verified `c68cbc` artifacts predate current source changes and cannot be reused as current-head evidence. Physical-router L4 remains NOT VERIFIED.
- Continue with a distinct caller-backed P1 in RC startup/result propagation or router/network-state transitions. Do not repeat completed WAN/VIPTV or DHCPv6 callback lock-order audits or make speculative optional-service/bridge-readiness edits.
## Verification boundary

- Latest integrated product-source SHA: `5a29eb6cc07d4f5312bbaf2d5b765d5b38bcdaf7`; this docs-only checkpoint is based on that SHA.
- Exact host Actions on `5a29eb6`: WAN DHCP callback #52263071582, DNSMasq #52263071547, WAN route #52263071527, daemon EINTR #52263071528, WAN teardown #52263071580, XUPnPD #52263071481, MiniUPnP config #52263071622, HTTPD #52263071714, Firewall Startup #52263071634, AP/router #52263071642, process lifecycle #52263071584, process inventory #52263071703 and NVRAM transaction audit #52263071518 all PASS. USB storage #52263071591 was IN_PROGRESS at last poll.
- Exact firmware Actions on `5a29eb6`: XY-C1 #52263071563 and Wireless DBDC #52263071537 were IN_PROGRESS at last poll. DBDC contains JCG-836PRO / BOARD_MT7615_DBDC and JCG-Q10Pro / BOARD_MT7915_DBDC jobs. Verify build, TRX and artifact steps on this exact SHA before claiming L3.
- Earlier product-source `c68cbc` had XY-C1 and both DBDC L3 PASS, but it does not cover later source changes in `6cafcf4` and `5a29eb6`.
- Immutable backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- No full local firmware checkout/build is claimed. Physical-router testing remains NOT VERIFIED; L4 is not claimed.
## Exact first action for the next GPT

1. Poll exact-head XY-C1 #52263071563 and Wireless DBDC #52263071537 for product SHA `5a29eb6cc07d4f5312bbaf2d5b765d5b38bcdaf7`; confirm Build XY-C1 + TRX + artifact, plus both DBDC board build/TRX/artifact steps. Close out USB storage #52263071591 if still running. If any run fails, inspect logs and fix before claiming L3.
2. Continue with a distinct caller-backed P1 in RC startup/result propagation or router/network-state transitions. Do not repeat completed DHCPv6 callback/IPTV lock-order reviews or make speculative edits to optional-service skip/bridge-readiness behavior. Use one complete Git tree/commit and non-forced expected-SHA update; never modify the backup.
3. Current main/product source before this docs checkpoint is `5a29eb6cc07d4f5312bbaf2d5b765d5b38bcdaf7`; immutable backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Any later C source change needs new exact-SHA checks and firmware builds.
