# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main and backup, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Base `main` before this slice: `43ddf51bbafd8f3273bf95698f28e455a4b3940c` (`fix(aria2): reapply required patch after interrupted extraction`). This slice adds a Shadowsocks source/host-regression atomic commit; obtain resulting SHA from live main on next handoff.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged, read-only.
- PR #1 remains closed/unmerged; prior valid work was ported directly to main in `74b66ff960457379518d13c723c44a3515e6a228`. No complete local checkout is available; GitHub complete-tree objects only.

## Completed work and exact-SHA evidence

- Dogcom CLI hardening: `457dbc9efb1af94c7b67bf065f9dd2b7950c4e9e`, CLI host regression #52171229394 PASS.
- Dogcom DHCP/PPPoE parser guards + workflow fail-fast: `1bef6e18e09bf041b94fd1322d5fb50d99827469`; exact Dogcom #52172811333 PASS (patch, package build/warnings, CLI invalid paths, both config parsers).
- LAN DNS NULL normalization before legacy `foreach`: `4d33c54345cb68525323cc31bda157e9da22d77a`; WAN DHCP callback #52173463939 PASS on 4d33; DBDC #52173464020 PASS on that exact SHA for JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615 including Build/TRX/artifacts; XY-C1 #52173463850 also PASS on that exact SHA through Build/TRX/artifacts. No physical router L4.
- Aria2 patch fail-fast: `95443ee499c9e240836310b118038915778d8034`; exact Actions #52174695013 passed make regression, upstream configure/compile, confinement runtime and shipped MIPS/uClibc helper link-check.
- Aria2 interrupted-extraction recovery: `43ddf51bbafd8f3273bf95698f28e455a4b3940c`; exact #52175051263 was still in progress at last check, Make-target recovery regression and configure/compile passed, nested-output and MIPS/uClibc checks pending. XY-C1 #52175051249 on 43dd was at Build; no L3 claim.
- AI handoff checker #52175051258 PASS on 43dd; earlier ancestor #52174310381 failed a missing heading, corrected and validated on 43dd.

## Active task: Shadowsocks TPROXY cleanup must not hide orphaned kernel state

- Existing `ss-rules:flush_r()` propagated iptables save/parse/chain/include failures but ignored every TPROXY `ip rule del`, local loopback route deletion and ten `ipset -X` failures. Failed deletion could leave stale fwmark→loopback routing or busy ipsets while cleanup returned success.
- Added live-state queries before removal; already-absent state is idempotent success. Deletes that fail are checked again to handle concurrent disappearance, otherwise their backend failure propagates. Duplicate rule/route removal is bounded to 32 attempts. Each SS-owned set is enumerated and destroyed only if present; persistent failure stops cleanup before publishing an empty firewall include.
- Added state-file injected rule/route/ipset failure cases and successful cleanup assertions to `trunk/user/shadowsocks/tests/start_status.sh`. The existing Shadowsocks lifecycle Action runs the start-status regression.
- Exact-head Actions for this slice are pending; no local checkout, test, product build or physical L4.

## Verification boundary

- Dogcom L2 PASS on exact SHA 1bef (#52172811333).
- LAN host checks and production XY-C1/DBDC L3 PASS on exact 4d33; no physical L4.
- Aria2 full compile/confinement/MIPS helper link check PASS on 95443. Descendant 43dd Aria2 and XY-C1 workflows were pending at last poll; exact latest tree completion needed.
- Shadowsocks changes have not run on CI yet. No local shell tests or hardware validation claimed.

## Exact first action for the next GPT

1. Inspect exact-head Shadowsocks lifecycle Actions. Confirm shell syntax, original startup status, new TPROXY rule/route/ipset injected cleanup failure tests, process/lifecycle tests and source-contract checker pass. Fix any actual failed step from its logs.
2. Poll Aria2 #52175051263 and XY-C1 #52175051249 for exact SHA 43dd; require upstream compile, nested output/traversal, MIPS/uClibc helper smoke and XY Build/TRX/artifact before assigning L3.
3. Continue a distinct P1 network or service-lifecycle defect. Do not repeat closed Dogcom, LAN DNS macro, DHCPv6 IA, DHCP routes or wireless teardown work without new failure evidence.
4. Keep main-only atomic complete trees, expected-SHA non-forced updates and immutable backup. Record exact SHAs; never invent local/hardware results.
