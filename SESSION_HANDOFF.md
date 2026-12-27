# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main and backup, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current main: d564c6583c5dae338eced795ac5d431aaaa3b58b (adds the process-lifecycle integration contract correction for the detect_link PID-file readiness wrapper; source fixes remain in the ancestors).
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



## Active task

- RWFS UBI sysfs-class fix `7e2fc935d36d54ad5a5edab8dc57a6fdee405d50`: fail closed unless `/sys/class/ubi` exists as a directory before interpreting a per-device ENOENT as ABSENT. Exact USB storage #52183576294, Process lifecycle #52183576324 and XY-C1 #52183576254 PASS. Wireless DBDC #52183576226 remained IN_PROGRESS at last poll; NVRAM transaction #52183576271 was CANCELLED.
- RWFS MTD errno fix `995cd354c1822c48a608f942d835c27dab99bdaa`: mount/unmount callers preserve `/proc/mtd` read/permission/parse errors while retaining ENODEV for a missing configured partition. GNU89 regression covers valid index, ENOENT/no-errno, EIO, EACCES and EINVAL. Checker corrections are `c9483c2c69a55a09b3690dc322bec5c370545323` and `5be5e13394d37f80430317ceddd6163413fb868b`. Exact 5be XY-C1 #52184454640 PASS; Process lifecycle #52184454645 failed only on the stale detect_link direct-call source assertion at line 1411, not on the RWFS test.
- The stale Process lifecycle source contract was corrected in current main `d564c6583c5dae338eced795ac5d431aaaa3b58b`, tracing `dl_pidfile_signal`, `dl_wait_for_pidfile_ready`, the retry wrapper, and the SIGUSR1/SIGHUP call sites. Exact d564 Process lifecycle #52184874391 PASS (156/156 steps); ESRCH race #52184874399 PASS; HTTPD security #52184874467 PASS; LLTD lifecycle #52184874544 PASS.
- Concurrent detect_link fix `6a8e2dc9a9c68f815e30a9f068680f63742d7116`: SIGUSR1 reset and SIGHUP front-LED notifications share bounded ENOENT-only PID-file readiness wait/re-signal. Test compile/source/PASS-output corrections are `2409575b9e346b7caf696381576bf8b5a6fbb3ee`, `84ca51b306fd0f946bc25193bc4d371527d76e49` and `2c19a48594b174989cf9e5bf02dbf822c28e88ef`; exact detect_link workflow #52184556077 PASS on 2c19.
- Current source baseline is main `d564c6583c5dae338eced795ac5d431aaaa3b58b`. No complete local checkout is available; no local C/Python execution, local MIPS build, target runtime L3, or physical-router L4 is claimed.
- The P1 `init_router()` / `start_services_once()` first-error aggregation, optional/fatal gates, and wireless 802.1X fatal rollback were reviewed without finding a reproducible defect; do not repeat that audit. Continue the roadmap's P1 network/wireless/router-state consistency queue with a distinct caller-backed defect and regression. Preserve checked configuration snapshots, reject unsafe selectors before side effects, and keep first-error/rollback behavior.

## Verification boundary and outstanding Actions

- Exact current main `d564c6583c5dae338eced795ac5d431aaaa3b58b`: Process inventory/lifecycle #52184874391 PASS (156/156); service lifecycle ESRCH race #52184874399 PASS; HTTPD Authentication/Security #52184874467 PASS; LLTD daemon lifecycle #52184874544 PASS. All four runs have exact `head_sha` d564.
- Exact MTD/RWFS source baseline `5be5e13394d37f80430317ceddd6163413fb868b`: XY-C1 #52184454640 PASS; Process lifecycle #52184454645 failed only at the outdated detect_link source assertion (line 1411), subsequently corrected and fully passing on exact d564. HTTPD #52184454642 PASS.
- Exact UBI source SHA `7e2fc935d36d54ad5a5edab8dc57a6fdee405d50`: USB storage #52183576294, Process lifecycle #52183576324, and XY-C1 #52183576254 PASS. DBDC #52183576226 remains IN_PROGRESS at last poll; NVRAM transaction #52183576271 CANCELLED.
- Exact detect_link feature contract SHA `2c19a48594b174989cf9e5bf02dbf822c28e88ef`: signal lifecycle #52184556077, AI handoff docs #52184556058, workflow-size guard #52184556067 and HTTPD #52184556018 PASS.
- Historical failures on 240/84/c948/5be were stale CI source-contract expectations or a missing test include, not an unaddressed MTD source/test failure; corrected descendants are listed above. Never transfer a descendant PASS to its ancestor SHA.
- No local shell/C tests or local MIPS build were run. Hosted exact-SHA workflows provide GNU89/ASan/UBSan and source-contract coverage. Firmware Build/TRX status is recorded only where the exact XY-C1 workflow passed; target runtime L3 and physical-router L4 remain NOT VERIFIED.
## Exact first action for the next GPT

1. Recheck exact-7e DBDC #52183576226 and confirm its `head_sha`; do not wait before beginning other work.
2. Continue P1 network/wireless/router-state consistency from `REFACTOR_ROADMAP.md`. Trace one concrete caller-to-callee transition where a checked configuration read or selector controls a side effect; add a focused GNU89 regression and exact source-contract coverage only after establishing a reproducible defect.
3. Keep `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807` read-only. Keep all Actions claims tied to exact SHAs and do not reopen closed PID-file/MTD/UBI slices without new evidence.
