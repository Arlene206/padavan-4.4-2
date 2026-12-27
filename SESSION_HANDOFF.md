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

- Exact SHA 540016028c26798323615b652e51d7851dffd389: process inventory #52180980600 PASS, AI handoff #52180980519 PASS, HTTPD #52180980554 PASS, and completed MiniUPnP/802.1x checks PASS. XY-C1 #52180980570, Aria2 path-confinement #52180980671 and process lifecycle regression #52180980508 were still running at last check.
- Two host-only Aria2 follow-up issues remain on 540016. Process-identity #52180980666 failed because check_aria2_process_identity.py still expected the retired single race marker after the test was split into independent status and stop cases. Storage hotplug #52180980619 reached the full launcher regression and exposed an incomplete procfs fixture: the fake delayed aria2c process recorded fd 7 but omitted inherited fd 9, so the new identity check correctly reported UNKNOWN during launch rollback. The fixture now records the actual pinned fd 9 target from the launcher and recreates /proc/123/fd/9; the checker is updated to assert both status and stop markers and fixture coverage.
- Follow-up Actions are pending on the next exact SHA. No complete local checkout, local shell run, target firmware runtime L3 or physical-router L4 is available/claimed.
- Next independent P1 item: fix PID 1's SIGCHLD-handler-failure idle-console path. init_main_loop currently only polls when noconsole || console_shell_pid || wait_mask_build_status != 0; with a usable console, no console child and successful mask creation, it can call sigsuspend despite no installed SIGCHLD handler, leaving child exits/zombies unwoken. Polling policy explicitly says no handler requires a permanent bounded poll. Make the polling guard unconditional before waiting, update the source contract, and verify PID1 regression Actions.

## Verification boundary and outstanding Actions

- Shadowsocks source and full host startup/lifecycle L2 PASS on exact SHA cfb (#52176334986); no target router runtime or physical L4.
- Aria2 full compile/confinement/MIPS helper check passed on exact SHA `21bc0e6063ec499f9372cb0418e28158188001d5`: #52176174030 completed PASS through configure/compile, nested-output/traversal rejection and shipped MIPS/uClibc helper link-check. XY-C1 #52176173949 was host-only; Build/TRX/artifacts were correctly skipped because that commit changed only Aria2 tests/docs.
- On exact source/test SHA cfb, XY-C1 #52176335167 and process lifecycle #52176335021 both COMPLETED SUCCESS. The current commit changed only Shadowsocks tests/docs, not firmware production inputs.
- Production firmware L3 evidence for source commit 4d33 remains valid as stated above. No hardware L4 is claimed.
- No local shell test or local MIPS build was run; there is no full checkout.

## Exact first action for the next GPT

1. Check Aria2 process-identity, storage-hotplug and process-lifecycle workflows for THIS COMMIT by exact head_sha. Confirm source-contract markers match the two independent FD9 race cases and the storage launcher fixture creates the actual inherited fd 9 target.
2. Check d8fad/721b/540016 Aria2 path-confinement and XY-C1 results only against their own exact SHAs.
3. Implement the PID 1 SIGCHLD fallback polling correction described above. Keep SIGCHLD-handler failure in permanent one-second WNOHANG polling even when an interactive recovery console is available; update check_pid1_signal_contract.py, then validate the PID1 workflow and firmware Build gate.
4. Do not reopen the shared PID-file ENOENT path: it already performs complete and repeated procfs/authority validation and has live-process EAGAIN coverage.
