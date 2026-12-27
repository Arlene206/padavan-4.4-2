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

- Aria2 FD9 follow-up commit 372a05c6da9b6f301d49ea7e6c0735427a815d25 repairs the stale process-identity source-contract marker and models the real inherited download fd 9 in the delayed-launch storage fixture. Its exact process-identity, storage-hotplug and lifecycle Actions were pending immediately after push; inspect them by exact head_sha before declaring PASS.
- P1 PID 1 SIGCHLD fallback defect fixed in this slice: when SIGCHLD handler installation fails, init_main_loop now always exits its event-wait loop into the existing bounded WNOHANG/sleep polling path, even when the interactive console is available, no console child is tracked, and the wait mask was built successfully. The prior conditional could reach sigsuspend with no SIGCHLD handler to wake it, leaving child exits unreaped. Source contract now prohibits that conditional and pins the unconditional break before console-shell-reap handling and sigsuspend.
- Exact PID1 Actions for this commit are pending. No complete local checkout or local shell/host C execution is available in this session; no target firmware runtime L3 or physical-router L4 is claimed.
- Continue P1 RC/PID 1 startup-result propagation with a distinct caller-backed gap after exact-SHA verification. The shared PID-file ENOENT authority path has already been traced and correctly performs full procfs scans, stable authority rereads and UNKNOWN/EAGAIN for a live same-name process; do not repeat that audit.

## Verification boundary and outstanding Actions

- Shadowsocks source and full host startup/lifecycle L2 PASS on exact SHA cfb (#52176334986); no target router runtime or physical L4.
- Aria2 full compile/confinement/MIPS helper check passed on exact SHA `21bc0e6063ec499f9372cb0418e28158188001d5`: #52176174030 completed PASS through configure/compile, nested-output/traversal rejection and shipped MIPS/uClibc helper link-check. XY-C1 #52176173949 was host-only; Build/TRX/artifacts were correctly skipped because that commit changed only Aria2 tests/docs.
- On exact source/test SHA cfb, XY-C1 #52176335167 and process lifecycle #52176335021 both COMPLETED SUCCESS. The current commit changed only Shadowsocks tests/docs, not firmware production inputs.
- Production firmware L3 evidence for source commit 4d33 remains valid as stated above. No hardware L4 is claimed.
- No local shell test or local MIPS build was run; there is no full checkout.

## Exact first action for the next GPT

1. Check Aria2 process-identity, storage-hotplug and process-lifecycle workflows for SHA 372a05c6da9b6f301d49ea7e6c0735427a815d25 by exact head_sha; confirm checker and delayed procfs fixture fixes pass.
2. Check PID 1 emergency-shutdown-wait regression and firmware XY-C1 Build for THIS COMMIT by exact head_sha. The PID1 contract must show unconditional polling before console-shell reap handling and sigsuspend; no local test is claimed.
3. Continue P1 RC/PID 1 startup-result propagation with a new concrete defect, preserving first-error and rollback semantics. Do not re-audit the already-tested shared PID-file ENOENT path.
