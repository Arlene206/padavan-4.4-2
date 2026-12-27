# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main and backup, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Base `main` before this handoff checkpoint: `cfb474cbe136abc24d0e3476e8e7f1f0c67e34c4` (`test(shadowsocks): fix command log newline formatting`). This is a docs-only checkpoint commit layered on that source/test head; resolve the new `main` SHA next session.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- PR #1 remains closed/unmerged; valid prior work was ported directly to main at `74b66ff960457379518d13c723c44a3515e6a228`. No complete local checkout exists; use GitHub blobs/tree/commit/ref APIs.

## Completed work and exact-SHA evidence

- Dogcom CLI path hardening: `457dbc9efb1af94c7b67bf065f9dd2b7950c4e9e`; CLI host regression #52171229394 PASS.
- Dogcom DHCP/PPPoE parser guards plus fail-fast workflow: `1bef6e18e09bf041b94fd1322d5fb50d99827469`; exact Dogcom #52172811333 PASS (patch application, build/warning gate, CLI invalid-path cases, both parser modes).
- LAN DNS NULL normalization before legacy `foreach`: `4d33c54345cb68525323cc31bda157e9da22d77a`; WAN DHCP callback #52173463939 PASS; XY-C1 #52173463850 PASS and DBDC #52173464020 PASS for both JCG boards through firmware Build, TRX verification and artifact upload on that exact SHA. No physical L4.
- Aria2 extraction fail-fast: `95443ee499c9e240836310b118038915778d8034`; exact #52174695013 completed Make regression, upstream configure/compile, path-confinement runtime and shipped MIPS/uClibc helper link-check.
- Aria2 interrupted-extraction recovery: `43ddf51bbafd8f3273bf95698f28e455a4b3940c`; exact #52175051263 completed the make regression, configure/compile, safe nested outputs/traversal rejection and MIPS/uClibc helper link-check.
- Aria2 dependency-graph regression/docs follow-up: `21bc0e6063ec499f9372cb0418e28158188001d5`; exact Aria2 Action #52176174030 passed its `Verify package setup is serialized under parallel make` step; `Configure and compile patched Aria2` was in progress at last poll. XY-C1 #52176173949 completed host regressions successfully, then correctly skipped production Build/TRX/artifact because the commit contained only Aria2 test and handoff/log updates.
- Shadowsocks TPROXY cleanup hardening: `cce4a69e18c9daabec788fa8a1c92fe81d5a93e2`. Exact fixture corrections landed in `57a2444219b306107c043f5c52efb6893051622b` (line continuations) and `cfb474cbe136abc24d0e3476e8e7f1f0c67e34c4` (quoted-heredoc mock loggers). Exact Shadowsocks Action #52176334986 on cfb completed SUCCESS: shell syntax, full startup status regression including injected TPROXY policy-rule/route/ipset delete failures and successful cleanup, DNSMasq directive cleanup, bounded process lifecycle, lifecycle lock/action serialization, adblock publication, and shutdown ordering/ROMFS integration all PASS.
- AI handoff contract #52176334993 on cfb completed SUCCESS. Process inventory #52176334970 on cfb completed SUCCESS.

## Verification boundary and outstanding Actions

- Shadowsocks source and full host startup/lifecycle L2 PASS on exact SHA cfb (#52176334986); no target router runtime or physical L4.
- Aria2 full compile/confinement/MIPS helper check passed on 43dd. The 21bc descendant's Aria2 action #52176174030 passed patch application and Make dependency regression but compile was still running at the last poll; inspect the final nested-output test and shipped-toolchain step. The 21bc XY-C1 workflow #52176173949 was host-only; its Build/TRX/artifact steps were skipped because no production firmware inputs changed.
- On current source/test SHA cfb, XY-C1 #52176335167 and process lifecycle #52176335021 were still in progress at last poll. They are exact-head host/production validation respectively; poll their job steps before updating this record. The current commit changed only Shadowsocks test and documentation files, not firmware production inputs.
- Production firmware L3 evidence for source commit 4d33 remains valid as stated above. No hardware L4 is claimed.
- No local shell test or local MIPS build was run; there is no full checkout.

## Exact first action for the next GPT

1. Poll XY-C1 #52176335167 and process lifecycle #52176335021 for exact SHA `cfb474cbe136abc24d0e3476e8e7f1f0c67e34c4`. Record the final test steps; do not claim current-tree L3 if production Build/TRX/artifact were skipped or absent.
2. Poll Aria2 path-confinement action #52176174030 on exact SHA `21bc0e6063ec499f9372cb0418e28158188001d5`; require configure/compile, safe nested-output/traversal test and MIPS/uClibc helper link check to pass.
3. Resume the Aria2 storage-path-confinement source audit for a concrete descriptor-relative path or symlink/TOCTOU flaw; do not change code without a reproducible defect and focused host regression.
4. Continue a distinct P1 network/service-lifecycle defect. Do not repeat completed Dogcom, LAN DNS macro, DHCPv6 IA, DHCP route, wireless teardown, Shadowsocks TPROXY or completed Aria2 slices absent new evidence.
5. Keep main-only atomic complete-tree commits, expected-SHA non-forced ref updates and immutable backup. Record only exact SHA test evidence; never invent local/hardware results.