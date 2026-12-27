# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main and backup, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current main: 2c19a48594b174989cf9e5bf02dbf822c28e88ef (RWFS sysfs/MTD error-propagation fixes plus detect_link PID-file readiness retry and regression/contract corrections).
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



## Active task

- RWFS UBI detection (`7e2fc935d36d54ad5a5edab8dc57a6fdee405d50`): require `/sys/class/ubi` to exist as a directory before interpreting a missing per-device `ubiN` entry as ABSENT. Regression covers missing class ENOENT/EACCES, no errno, and non-directory. Exact USB storage #52183576294 and Process lifecycle #52183576324 PASS; XY-C1 #52183576254 and DBDC #52183576226 remain IN_PROGRESS at last poll.
- RWFS MTD lookup status (`995cd354c1822c48a608f942d835c27dab99bdaa`): both `mount_rwfs_partition()` and `umount_rwfs_partition()` now preserve real `/proc/mtd` errors instead of flattening every negative lookup to ENODEV; missing partition ENOENT keeps the legacy ENODEV contract. `storage_rwfs_mtd_lookup_status()` GNU89 regression covers valid index, ENOENT, no errno, EIO, EACCES and EINVAL. Checker fixes are in `c9483c2c69a55a09b3690dc322bec5c370545323` and `5be5e13394d37f80430317ceddd6163413fb868b`.
- Exact Actions for the fixed MTD checker/source: Process lifecycle #52184454645 and XY-C1 #52184454640 were IN_PROGRESS at last poll; HTTPD #52184454642 PASS. The earlier c948 XY failure and 240 XY failure were caused by the checker expecting the old direct `if (mtd_rwfs < 0) return ENODEV` implementation; that stale assertion was corrected in 5be. Do not mark those historical failed runs PASS.
- Concurrent P1 detect_link fix (source commit `6a8e2dc9a9c68f815e30a9f068680f63742d7116`): SIGUSR1 reset and SIGHUP front-LED notification now share ENOENT-only bounded PID-file readiness wait/re-signal; EACCES, timeout and retry errors survive. Test compile fix (`<signal.h>`) and workflow contract fixes are in 240, 84 and current `2c19`. Exact current-main detect_link Action #52184556077 PASS.
- Current source baseline is main `2c19a48594b174989cf9e5bf02dbf822c28e88ef`. No complete local checkout is available; no local C/Python run, target runtime L3, production firmware Build/TRX/artifact completion or physical-router L4 is claimed.
- Continue the P1 RC/PID1 startup-result propagation queue with a distinct caller-backed defect. `init_router()` / `start_services_once()` first-error aggregation and wireless 802.1X fatal rollback gate were reviewed; no defect was changed in that review. Do not repeat completed PID-file ENOENT authority or PID1 guarded console/reap audits absent new evidence.

## Verification boundary and outstanding Actions

- Exact current main `2c19a48594b174989cf9e5bf02dbf822c28e88ef`: detect_link signal lifecycle #52184556077 PASS; AI handoff docs #52184556058 PASS; workflow file-size guard #52184556067 PASS; HTTPD #52184556018 PASS.
- Exact MTD checker/source SHA `5be5e13394d37f80430317ceddd6163413fb868b`: Process inventory/lifecycle #52184454645 and XY-C1 firmware #52184454640 were IN_PROGRESS at last poll; HTTPD #52184454642 PASS. Continue polling these IDs and verify their `head_sha` remains exactly 5be.
- Exact UBI sysfs fix SHA `7e2fc935d36d54ad5a5edab8dc57a6fdee405d50`: USB storage #52183576294, Process lifecycle #52183576324, HTTPD #52183576132 and the listed process/network regression suite PASS. XY-C1 #52183576254 and wireless DBDC #52183576226 remain IN_PROGRESS at last poll; NVRAM transaction #52183576271 CANCELLED.
- The failed c948/240 XY runs were stale static-check assertions, not C compile/test failures; the assertion was fixed and re-run under exact 5be. The detect_link Action failures on 6a8/240/84 were successively fixed (missing signal.h, outdated retry source assertion, outdated PASS output text); current exact-main detect_link Action is PASS.
- No local shell/C tests or local MIPS build were run. The exact-SHA Actions provide hosted GNU89/ASan/UBSan and source-contract coverage. No target runtime L3 or physical-router L4 validation is claimed.
## Exact first action for the next GPT

1. Poll exact-5be Actions #52184454645 (Process inventory/lifecycle) and #52184454640 (XY-C1 firmware); inspect failing job steps/logs and fix any actual failure. Do not wait before moving to independent work.
2. Poll exact-7e XY-C1 #52183576254 and DBDC #52183576226 if still active; keep their results attached only to SHA `7e2fc935d36d54ad5a5edab8dc57a6fdee405d50`.
3. Continue P1 RC/PID1 startup-result propagation with a new caller-backed defect and regression; preserve first-error, rollback and error provenance. Keep the backup read-only and maintain exact-SHA Actions discipline.
