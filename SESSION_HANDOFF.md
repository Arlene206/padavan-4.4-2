# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main and backup, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current main: 7e2fc935d36d54ad5a5edab8dc57a6fdee405d50 (RWFS UBI sysfs-class fail-closed source and regression fix; parent 371369d238f6bae7fe01b82775023f7cbcfcc329).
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


## Active task

- Concurrent main baseline at rebase: 995cd354c1822c48a608f942d835c27dab99bdaa. The preceding 7e2fc update hardened RWFS UBI attachment detection; process inventory, service ESRCH, firewall, DNSMasq, crond, MAC, router-mode, DHCP callback, watchdog, mdev, WAN-route, USB-modem identity and AP-mode checks passed. NVRAM boundary #52183576271, wireless DBDC #52183576226, XY-C1 build #52183576254, USB hotplug #52183576294, EEPROM MTD #52183576210, process-lifecycle regression #52183576324 and HTTPD #52183576132 were still running at last poll.
- New P1 notification fix: notify_reset_detect_link() already retried SIGUSR1 after PID-file ENOENT plus bounded detect_link_wait_for_ready(), but notify_leds_detect_link() sent SIGHUP only once. A monitor visible in procfs before validated PID-file publication could miss the front-LED refresh. Both now use a shared ENOENT-only bounded readiness-wait/re-signal policy; EACCES, readiness timeout and second-signal errors are preserved. Host regression covers immediate success, no retry on non-ENOENT, successful retry, timeout and retry failure.
- Exact detect-link-signal-stability Action for this commit is pending. No local full checkout or shell/C test run was available; no target runtime L3 or hardware L4 is claimed.
- Continue distinct caller-backed RC/PID1 startup/rollback work after exact-SHA verification; do not repeat the shared PID-file ENOENT authority scan or PID1 guarded console/reap audit absent new evidence.

## Verification boundary and outstanding Actions

- Exact 7e2fc runs completed SUCCESS: process inventory, service ESRCH, Firewall Startup, DNSMasq, Crond, MAC conversion, router-mode, WAN DHCP callback, watchdog, mdev, WAN-route, USB modem identity and AP/router checked-consumer regressions.
- Exact 7e2fc runs still pending at last poll: NVRAM boundary #52183576271, wireless DBDC #52183576226, XY-C1 firmware #52183576254, USB hotplug #52183576294, EEPROM MTD #52183576210, process-lifecycle regression #52183576324 and HTTPD #52183576132.
- PID1 emergency shutdown wait #52182425599 passed on 371369. The experimental unconditional poll break was reverted; current code retains guarded polling and async recovery-console reap/restart.
- Aria2 process identity passed on 3f9 (#52181990862); package build/confinement/MIPS helper PASS is exact to 21bc0e6063ec499f9372cb0418e28158188001d5 (#52176174030).
- detect_link reset/front-LED ENOENT readiness retry and regression are included in THIS SHA; exact Action pending. No local tests, target runtime L3, firmware image validation or physical L4 claimed.

## Exact first action for the next GPT

1. Inspect exact-7e2fc935d36d54ad5a5edab8dc57a6fdee405d50 Actions #52183576294 (USB storage), #52183576324 (process lifecycle), #52183576254 (XY-C1), and #52183576226 (DBDC). If any fail, inspect t
## Exact first action for the next GPT

1. Check this commit's exact detect-link-signal-stability Action; validate GNU89/ASan policy test and source contract for both SIGUSR1 and SIGHUP ENOENT-only readiness retry.
2. Poll 7e2fc workflow IDs by their exact SHA: NVRAM #52183576271, DBDC #52183576226, XY-C1 #52183576254, USB hotplug #52183576294, EEPROM MTD #52183576210, process lifecycle #52183576324 and HTTPD #52183576132.
3. Continue a distinct caller-backed RC/PID1 startup/rollback defect; preserve first-error, cleanup and bounded retry semantics.
