# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main and backup, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main` source baseline: `82dcc03a79a292c81a1bb5b7178edef9b32a3a20` (watchdog now fails closed for malformed/oversized radio and guest schedule fields).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- PR #1 remains closed/unmerged; valid prior work was ported directly to main at `74b66ff960457379518d13c723c44a3515e6a228`. No complete local checkout exists; use GitHub blobs/tree/commit/ref APIs.


## Completed work and exact-SHA evidence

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
- Oversized schedule-value follow-up: `82dcc03a79a292c81a1bb5b7178edef9b32a3a20` also treats `ENAMETOOLONG` from bounded NVRAM string reads as invalid persisted configuration (otherwise the watchdog would preserve ON for an overlong schedule). Added the policy regression and workflow source assertion. Exact watchdog #52188363981 PASS (GNU89/Werror + ASan/UBSan; `watchdog_wireless_state_policy` test and scheduler source contract both PASS); AI docs #52188363902, process inventory #52188363851, AP/router #52188363858, HTTPD security #52188364094 and workflow-size #52188363863 PASS. XY-C1 #52188363998, DBDC #52188363944 and NVRAM audit #52188363993 remain IN_PROGRESS at last poll.



## Active task

- Current source baseline: `82dcc03a79a292c81a1bb5b7178edef9b32a3a20`.
- Closed this slice's radio schedule state gap in `net_wifi.c`: schedule values are validated in the transaction snapshot; snapshot failure clears the ON output. In `watchdog.c::watchdog_wireless_band_timecheck()`, malformed persisted radio/guest schedules now trigger OFF notifications and retry if PID 1 does not accept the queue event. A successful radio-OFF queue invalidates the cached guest state because all guest VIFs are torn down.
- Follow-up review found bounded string reads report overlong NVRAM values as `ENAMETOOLONG`, not only `EINVAL/EOVERFLOW`; without recognizing it, oversized date/time values could still preserve stale ON. Commit `82dcc03` extends the classifier and regression.
- Exact watchdog tests on 82dcc: GNU89 `-Wall -Wextra -Werror`, ASan/UBSan, watchdog wireless tri-state policy binary PASS; radio/guest scheduler source contract PASS. No local checkout/test execution.
- Do not conflate config errors with transient backend errors: EIO/EACCES remain cache-preserving; only EINVAL/EOVERFLOW/ENAMETOOLONG trigger fail-closed OFF.
- Earlier LAN bridge selector/callback slices, RWFS UBI/MTD, detect_link readiness and PID 1/init_router first-error work are complete; do not repeat their audits without new evidence. Continue with a distinct caller-backed P1 network/wireless/router-state or process/service lifecycle defect.
- No complete local checkout exists. No local C/Python run, target MIPS build, TRX/artifact L3 or physical-router L4 is claimed unless an exact-SHA Action below completes that stage.


## Verification boundary and outstanding Actions

- Exact source SHA `82dcc03a79a292c81a1bb5b7178edef9b32a3a20`: watchdog signal lifecycle #52188363981 PASS; AI handoff docs #52188363902 PASS; workflow-size guard #52188363863 PASS; AP/router #52188363858 PASS; process inventory #52188363851 PASS; HTTPD authentication/security #52188364094 PASS.
- Still IN_PROGRESS on exact 82dcc: XY-C1 #52188363998, Wireless DBDC production cross-build #52188363944 and NVRAM transaction boundary audit #52188363993. Verify each by exact `head_sha`; do not treat a pending result as PASS.
- Exact source SHA `e07f07487af9e6108d17a162f664ce052a233dd4`: watchdog #52188162260, AI docs #52188161906, process inventory #52188161854, process lifecycle #52188162304, AP/router #52188162151, HTTPD security #52188162127, DNSMasq #52188162384, timezone #52188162180 and workflow-size #52188162211 PASS. NVRAM audit #52188162103 CANCELLED. XY-C1 #52188162267 and DBDC #52188162306 were IN_PROGRESS at last poll.
- The 82dcc watchdog job's log confirms GNU89/Werror/ASan/UBSan compilation and execution of `tests/watchdog_wireless_state_policy.c` (PASS), then the integrated radio/guest scheduler source contract (PASS). The separate NVRAM, XY-C1 and DBDC jobs are not inferred from this host test.
- No same-SHA XY-C1 Build + TRX verification + artifact-upload completion is recorded for 82dcc or e07; firmware L3 is NOT VERIFIED for these SHAs. Physical-router L4 remains NOT VERIFIED.
- Immutable backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.


## Exact first action for the next GPT

1. Poll exact-`82dcc03a79a292c81a1bb5b7178edef9b32a3a20` XY-C1 #52188363998, DBDC #52188363944 and NVRAM #52188363993; also reconcile pending exact-e07 firmware runs #52188162267/#52188162306. Diagnose failures from job logs. If any remain pending, continue independent work rather than waiting.
2. Start a distinct P1 caller-backed audit outside the closed schedule/bridge/DHCPv6 slices; prioritize `trunk/user/rc/src/net_wan.c` route/rollback consumers or a fresh process/service lifecycle path, and add a focused GNU89 regression for any reproduced defect.
3. Keep `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807` read-only. Do not reopen completed UBI, MTD, detect_link, LAN bridge or wireless-schedule slices without new evidence.
