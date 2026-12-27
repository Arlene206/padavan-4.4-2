# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main and backup, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Base `main` before this slice: `21bc0e6063ec499f9372cb0418e28158188001d5` (`docs: make aria2 parallel build-order test explicit`). This commit layers the Shadowsocks regression fixture correction on top of that concurrent, docs/test-only descendant; it does not revert it.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- PR #1 remains closed/unmerged; valid previous work was ported directly to main at `74b66ff960457379518d13c723c44a3515e6a228`. No complete local checkout is available; use GitHub Git objects for main-only atomic commits.

## Completed work and exact-SHA evidence

- Dogcom CLI hardening: `457dbc9efb1af94c7b67bf065f9dd2b7950c4e9e`; CLI host regression #52171229394 PASS.
- Dogcom DHCP/PPPoE parser guards and fail-fast workflow: `1bef6e18e09bf041b94fd1322d5fb50d99827469`; exact Dogcom #52172811333 PASS (patch application, package build/warnings, CLI invalid paths, both parser modes).
- LAN DNS NULL normalization before legacy `foreach`: `4d33c54345cb68525323cc31bda157e9da22d77a`; WAN DHCP callback #52173463939 PASS, XY-C1 #52173463850 PASS and DBDC #52173464020 PASS on that exact SHA through firmware Build/TRX/artifact upload for both JCG boards. No physical L4.
- Aria2 fail-fast source preparation: `95443ee499c9e240836310b118038915778d8034`; exact #52174695013 PASS through Make regression, upstream configure/compile, path-confinement runtime and shipped MIPS/uClibc helper link-check.
- Aria2 interrupted-extraction recovery: `43ddf51bbafd8f3273bf95698f28e455a4b3940c`; exact Action #52175051263 COMPLETED SUCCESS: Make-target recovery regression, configure/compile, nested output/traversal rejection and MIPS/uClibc helper link-check PASS.
- Aria2 parallel-build-order test/documentation descendant: #52175051263 exact build evidence above remains on its source ancestor 43dd; the follow-on `21bc0e6063ec499f9372cb0418e28158188001d5` updates `tests/parallel_build_order.sh`, `SESSION_HANDOFF.md` and `dev_log.md` to assert the Make target dependency graph and clean up duplicate workflow step YAML. Exact head action evidence for 21bc must be checked.
- AI handoff checker #52175051258 PASS on SHA 43dd. A former docs-only ancestor #52174310381 failed one required heading; later corrected and validated.

## Active task: Shadowsocks TPROXY cleanup failure propagation

- Production commit `cce4a69e18c9daabec788fa8a1c92fe81d5a93e2` changes `ss-rules:flush_r()` so TPROXY fwmark policy-rule removal, local loopback-route removal and all ten Shadowsocks-owned ipset destructions are confirmed against live state. Missing state is idempotent success; failed delete is rechecked for concurrent disappearance; remaining backend errors stop cleanup before publishing an empty include.
- First exact Actions #52175761422 on cce4 found a test-fixture bug: doubled backslashes before line endings were interpreted by `/bin/sh` as a standalone command (`\\: not found`). Fixture line continuations were corrected in `57a2444219b306107c043f5c52efb6893051622b`.
- Exact Actions #52176054209 on 57a244 passed all shell syntax and ran the pre-existing startup/firewall/TPROXY route-rule/ipset staging regressions, but stopped at the new assertion `flush_r did not attempt TPROXY ip rule deletion`. The real injected deletion status 71 propagated correctly; the assertion log was wrong because the fixture's quoted heredoc defined `printf '%s\\n'`, which emits literal backslash-n instead of a line break, so command log records were not separate lines.
- This slice changes only the two mock logging format strings inside the generated fixture to `printf '%s\n'`, preserving the production TPROXY helpers and test assertions. A fresh exact-head Shadowsocks lifecycle Action must execute the full regression before claiming completion.

## Verification boundary

- Dogcom L2 PASS on exact SHA 1bef (#52172811333).
- LAN DHCP host checks and XY-C1/DBDC firmware Build/TRX/artifacts L3 PASS on exact SHA 4d33; no physical router L4.
- Aria2 full compile/confinement/MIPS helper link-check PASS on exact SHA 43dd (#52175051263).
- Aria2 dependency-graph test was updated later in commit 21bc; check exact-head workflow results for 21bc before closing its documentation/test update.
- Shadowsocks exact cce4 syntax passed, but its first new test block failed from malformed line continuations; exact 57a244 syntax and all earlier regressions passed, but its newly-added mock log assertion failed due to doubled backslash in the quoted heredoc. Current fix is pending exact-head test. Do not report source L2 PASS before all tests finish.
- No local shell test, local firmware build, or physical router L4 is claimed; no full checkout is available.

## Exact first action for the next GPT

1. Inspect the exact-head Shadowsocks lifecycle Action triggered by the mock logger fix. Require shell syntax, complete `start_status.sh` including injected rule/route/ipset failures and success cleanup, DNSMasq cleanup, process lifecycle, lock serialization, adblock publication and source-contract validation to PASS. Fix any failure from its job log.
2. Check exact-head Actions for the 21bc Aria2 dependency-graph test/docs update. The Aria2 production build/confinement/MIPS validation itself already passed on 43dd.
3. Poll XY-C1 production Action #52175051249 on exact SHA `43ddf51bbafd8f3273bf95698f28e455a4b3940c`; require Build, TRX verification and artifact upload before recording L3.
4. Continue a distinct P1 network/service-lifecycle defect. Do not repeat completed Dogcom, LAN DNS macro, DHCPv6 IA, DHCP route, wireless teardown, or Aria2 slices without new failure evidence.
5. Preserve main-only atomic complete-tree commits, expected-SHA non-forced updates and immutable backup. Record exact SHA evidence; never invent local or hardware results.