# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main and backup, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Base `main` before the current test-fix slice: `cce4a69e18c9daabec788fa8a1c92fe81d5a93e2` (`fix(shadowsocks): fail closed on TPROXY cleanup errors`). The current slice fixes the exact-head regression fixture; resolve its commit from live `main`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged, read-only.
- PR #1 remains closed/unmerged; prior valid work was ported directly to main in `74b66ff960457379518d13c723c44a3515e6a228`. No complete local checkout is available; GitHub complete-tree objects only.

## Completed work and exact-SHA evidence

- Dogcom CLI hardening: `457dbc9efb1af94c7b67bf065f9dd2b7950c4e9e`, CLI host regression #52171229394 PASS.
- Dogcom DHCP/PPPoE parser guards + workflow fail-fast: `1bef6e18e09bf041b94fd1322d5fb50d99827469`; exact Dogcom #52172811333 PASS (patch, package build/warnings, CLI invalid paths, both config parsers).
- LAN DNS NULL normalization before legacy `foreach`: `4d33c54345cb68525323cc31bda157e9da22d77a`; WAN DHCP callback #52173463939 PASS on 4d33; DBDC #52173464020 PASS on that exact SHA for JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615 including Build/TRX/artifacts; XY-C1 #52173463850 also PASS on that exact SHA through Build/TRX/artifacts. No physical router L4.
- Aria2 patch fail-fast: `95443ee499c9e240836310b118038915778d8034`; exact Actions #52174695013 passed make regression, upstream configure/compile, confinement runtime and shipped MIPS/uClibc helper link-check.
- Aria2 interrupted-extraction recovery: `43ddf51bbafd8f3273bf95698f28e455a4b3940c`; exact Aria2 Action #52175051263 COMPLETED SUCCESS: Make-target recovery regression, configure/compile, safe nested outputs/traversal rejection and shipped MIPS/uClibc helper link-check all PASS. XY-C1 #52175051249 on 43dd was in progress at last poll; refresh its status.
- AI handoff checker #52175051258 PASS on 43dd; earlier ancestor #52174310381 failed a missing heading, corrected and validated on 43dd.

## Active task

- Aria2 parallel build-order guard updated on base `57a2444219b306107c043f5c52efb6893051622b`: extract_test already had the download dependency; the shell regression checks the Makefile dependency graph; workflow invocation is verified and any duplicate run key introduced around that step is removed.
- The path-confinement patch still requires a deeper source audit for symlink replacement/TOCTOU, descriptor-relative path traversal, safe rename/unlink and MIPS/uClibc compatibility.
- This slice is host-build infrastructure only. Exact-head Actions are required; no local MIPS build or router L4 validation is claimed.

## Verification boundary

- Dogcom L2 PASS on exact SHA 1bef (#52172811333).
- LAN host checks and production XY-C1/DBDC L3 PASS on exact 4d33; no physical L4.
- Aria2 full compile/confinement/MIPS helper link check PASS on 95443. Descendant 43dd Aria2 and XY-C1 workflows were pending at last poll; exact latest tree completion needed.
- Shadowsocks production shell syntax PASS on cce4; exact startup regression failed only at the new fixture's doubled escapes and skipped downstream tests. The corrected fixture is pending a fresh exact-head workflow. No local shell tests or hardware validation claimed.

## Exact first action for the next GPT

1. Verify exact-head aria2 path-confinement Actions, especially the host build-order test and MIPS/uClibc smoke.
2. Audit storage-path-confinement.patch for directory-fd anchoring and symlink/TOCTOU gaps, then add behavioral regression tests for any concrete gap.
3. Continue exact-head XY-C1/DBDC firmware validation. Preserve atomic main commits with non-forced expected-SHA updates and keep backup untouched.
