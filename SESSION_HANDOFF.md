# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main and backup, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Base `main` before this checkpoint repair: `598e6df2db6f5a27100a67beac6e4000db73b82c` (docs-only handoff state update). This commit restores the mandatory `## Active task` section required by the documentation validator.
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

- Aria2 path-confinement build regression #52180244835 is still in progress on exact source SHA `d8fad73557f0c03d4b7f87470c2f4bab57610c4a`; XY-C1 #52180244806 is also in progress. The path-confinement result is independent from the process-identity FD9 slice.
- FD9 identity was implemented on d8fad, but exact process-identity workflow #52180244704 failed at the reassignment race: the final FD9 observation treated a mid-inspection descriptor change as a definite non-match, and its regression expected ABSENT. The safe classification is UNKNOWN because the observation changed after initially matching; this follow-up changes the final FD9 recheck to status 2 and asserts status/stop fail closed with no signal. Process lifecycle #52180244626 and storage hotplug #52180244692 encountered the same shared Aria2 fixture failure; their other preceding regression steps passed.
- Exact follow-up process-identity Actions are pending on THIS COMMIT. d8fad AI handoff #52180244744 and the dedicated Process inventory workflow #52180244611 completed PASS. No local shell execution, target runtime L3 or physical-router L4 is claimed.
- Once this fix is host-verified, continue the P1 RC/PID 1 startup-result queue by tracing the shared `process_pidfile_read_identity()` implementation and its callers; do not reopen completed work absent new evidence.

## Verification boundary and outstanding Actions

- Shadowsocks source and full host startup/lifecycle L2 PASS on exact SHA cfb (#52176334986); no target router runtime or physical L4.
- Aria2 full compile/confinement/MIPS helper check passed on exact SHA `21bc0e6063ec499f9372cb0418e28158188001d5`: #52176174030 completed PASS through configure/compile, nested-output/traversal rejection and shipped MIPS/uClibc helper link-check. XY-C1 #52176173949 was host-only; Build/TRX/artifacts were correctly skipped because that commit changed only Aria2 tests/docs.
- On exact source/test SHA cfb, XY-C1 #52176335167 and process lifecycle #52176335021 both COMPLETED SUCCESS. The current commit changed only Shadowsocks tests/docs, not firmware production inputs.
- Production firmware L3 evidence for source commit 4d33 remains valid as stated above. No hardware L4 is claimed.
- No local shell test or local MIPS build was run; there is no full checkout.

## Exact first action for the next GPT

1. Check process-identity, process-lifecycle regression and storage hotplug workflows for THIS COMMIT by exact `head_sha`. Confirm the FD9 reassignment fixture reports UNKNOWN, stop returns UNKNOWN, no signal is sent, and the removable-volume Downloads/status tests pass.
2. Check the still-running Aria2 path-confinement #52180244835 and XY-C1 #52180244806 only as historical d8fad SHA runs; do not attribute them to the follow-up commit.
3. Continue P1 RC/PID 1 startup-result work: locate the shared `process_pidfile_read_identity()` implementation and trace ENOENT against a complete procfs inventory, plus callers and their first-error/rollback policy. Keep main-only atomic commits and immutable backup.
